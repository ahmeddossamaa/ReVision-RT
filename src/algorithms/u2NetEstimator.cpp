// src/algorithms/u2netEstimator.cpp
#include "u2NetEstimator.hpp"
#include "../utils/logger.hpp"

U2NetEstimator::U2NetEstimator(const std::string& modelPath) 
    : env(ORT_LOGGING_LEVEL_WARNING, "U2NetEstimator")
    , memoryInfo(Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault))
{
    sessionOptions.SetIntraOpNumThreads(4);
    sessionOptions.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    
    try {
        session = std::make_unique<Ort::Session>(env, modelPath.c_str(), sessionOptions);
        
        // Get input info
        size_t numInputNodes = session->GetInputCount();
        if (numInputNodes > 0) {
            auto inputName = session->GetInputNameAllocated(0, allocator);
            inputNames.push_back(inputName.get());
            inputNamePtrs.push_back(std::move(inputName));
            
            Ort::TypeInfo inputTypeInfo = session->GetInputTypeInfo(0);
            auto tensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
            inputShape = tensorInfo.GetShape();
            
            // U2Net expects [1, 3, 320, 320]
            inputHeight = static_cast<int>(inputShape[2]);
            inputWidth = static_cast<int>(inputShape[3]);
        }
        
        // Get output info (U2Net has multiple outputs, we use first)
        size_t numOutputNodes = session->GetOutputCount();
        if (numOutputNodes > 0) {
            auto outputName = session->GetOutputNameAllocated(0, allocator);
            outputNames.push_back(outputName.get());
            outputNamePtrs.push_back(std::move(outputName));
        }
        
        Logger::info("Loaded U2Net model: " + std::to_string(inputWidth) + "x" + 
                    std::to_string(inputHeight), "U2NetEstimator");
        
    } catch (const Ort::Exception& e) {
        Logger::error("Failed to load ONNX model: " + std::string(e.what()), "U2NetEstimator");
        throw;
    }
}

cv::Mat U2NetEstimator::preprocess(const cv::Mat& image) {
    // Resize to 320x320
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(inputWidth, inputHeight));
    
    // Convert BGR to RGB
    cv::Mat rgb;
    cv::cvtColor(resized, rgb, cv::COLOR_BGR2RGB);
    
    // Convert to float and normalize like PyTorch
    cv::Mat normalized;
    rgb.convertTo(normalized, CV_32F, 1.0 / 255.0);
    
    // ImageNet normalization: mean=[0.485, 0.456, 0.406], std=[0.229, 0.224, 0.225]
    std::vector<cv::Mat> channels(3);
    cv::split(normalized, channels);
    
    channels[0] = (channels[0] - 0.485) / 0.229;  // R
    channels[1] = (channels[1] - 0.456) / 0.224;  // G
    channels[2] = (channels[2] - 0.406) / 0.225;  // B
    
    cv::merge(channels, normalized);
    
    return normalized;
}

cv::Mat U2NetEstimator::postprocess(const std::vector<float>& output, 
                                    int originalWidth, int originalHeight) {
    // Output is [1, 1, H, W] - extract HxW
    cv::Mat saliency(inputHeight, inputWidth, CV_32F);
    std::copy(output.begin(), output.end(), (float*)saliency.data);
    
    // U2Net output is already in [0, 1] from sigmoid
    
    // Resize to original dimensions
    cv::Mat resized;
    cv::resize(saliency, resized, cv::Size(originalWidth, originalHeight));
    
    // Optional: Dilate boundaries like your Python code
    cv::Mat dilated;
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(10, 10));
    cv::dilate(resized, dilated, kernel, cv::Point(-1, -1), 2);
    
    // Combine original with dilated
    cv::Mat result;
    cv::max(resized, dilated, result);
    
    return result;
}

cv::Mat U2NetEstimator::estimate(const cv::Mat& image) {
    if (image.empty()) {
        Logger::error("Empty input image", "U2NetEstimator");
        return cv::Mat();
    }
    
    int originalHeight = image.rows;
    int originalWidth = image.cols;
    
    // Preprocess
    cv::Mat preprocessed = preprocess(image);
    
    // Convert to CHW format [3, H, W]
    std::vector<float> inputTensorValues;
    inputTensorValues.reserve(3 * inputHeight * inputWidth);
    
    std::vector<cv::Mat> channels(3);
    cv::split(preprocessed, channels);
    
    for (int c = 0; c < 3; ++c) {
        inputTensorValues.insert(inputTensorValues.end(), 
                                 (float*)channels[c].data, 
                                 (float*)channels[c].data + inputHeight * inputWidth);
    }
    
    // Create input tensor
    std::vector<int64_t> inputShapeFinal = {1, 3, inputHeight, inputWidth};
    Ort::Value inputTensor = Ort::Value::CreateTensor<float>(
        memoryInfo, 
        inputTensorValues.data(), 
        inputTensorValues.size(),
        inputShapeFinal.data(), 
        inputShapeFinal.size()
    );
    
    // Run inference
    try {
        auto outputTensors = session->Run(
            Ort::RunOptions{nullptr},
            inputNames.data(),
            &inputTensor,
            1,
            outputNames.data(),
            1
        );
        
        // Extract output
        float* outputData = outputTensors[0].GetTensorMutableData<float>();
        auto outputShape = outputTensors[0].GetTensorTypeAndShapeInfo().GetShape();
        
        size_t outputSize = 1;
        for (auto dim : outputShape) {
            outputSize *= dim;
        }
        
        std::vector<float> output(outputData, outputData + outputSize);
        
        // Postprocess
        return postprocess(output, originalWidth, originalHeight);
        
    } catch (const Ort::Exception& e) {
        Logger::error("Inference failed: " + std::string(e.what()), "U2NetEstimator");
        return cv::Mat();
    }
}