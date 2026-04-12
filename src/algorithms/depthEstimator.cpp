// src/ml/depthEstimator.cpp
#include "depthEstimator.hpp"
#include "../utils/logger.hpp"
#include <algorithm>

DepthEstimator::DepthEstimator(const std::string& modelPath) 
    : env(ORT_LOGGING_LEVEL_WARNING, "DepthEstimator")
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
            inputNamePtrs.push_back(std::move(inputName));  // Store the ptr
            
            Ort::TypeInfo inputTypeInfo = session->GetInputTypeInfo(0);
            auto tensorInfo = inputTypeInfo.GetTensorTypeAndShapeInfo();
            inputShape = tensorInfo.GetShape();
            
            inputHeight = static_cast<int>(inputShape[2]);
            inputWidth = static_cast<int>(inputShape[3]);
        }
        
        // Get output info
        size_t numOutputNodes = session->GetOutputCount();
        if (numOutputNodes > 0) {
            auto outputName = session->GetOutputNameAllocated(0, allocator);
            outputNames.push_back(outputName.get());
            outputNamePtrs.push_back(std::move(outputName));  // Store the ptr
        }
        
        Logger::info("Loaded depth model: " + std::to_string(inputWidth) + "x" + 
                    std::to_string(inputHeight), "DepthEstimator");
        
    } catch (const Ort::Exception& e) {
        Logger::error("Failed to load ONNX model: " + std::string(e.what()), "DepthEstimator");
        throw;
    }
}

cv::Mat DepthEstimator::preprocess(const cv::Mat& image) {
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(inputWidth, inputHeight));
    
    // Convert BGR to RGB
    cv::Mat rgb;
    cv::cvtColor(resized, rgb, cv::COLOR_BGR2RGB);
    
    // Normalize to [0, 1]
    cv::Mat normalized;
    rgb.convertTo(normalized, CV_32F, 1.0 / 255.0);
    
    return normalized;
}

cv::Mat DepthEstimator::postprocess(const std::vector<float>& output, 
                                    int originalWidth, int originalHeight) {
    // Output is [1, 1, H, W] - extract HxW
    cv::Mat depth(inputHeight, inputWidth, CV_32F);
    std::copy(output.begin(), output.end(), (float*)depth.data);
    
    // Normalize to [0, 1]
    double minVal, maxVal;
    cv::minMaxLoc(depth, &minVal, &maxVal);
    depth = (depth - minVal) / (maxVal - minVal);
    
    // Resize to original dimensions
    cv::Mat resized;
    cv::resize(depth, resized, cv::Size(originalWidth, originalHeight));
    
    return resized;
}

cv::Mat DepthEstimator::estimate(const cv::Mat& image) {
    if (image.empty()) {
        Logger::error("Empty input image", "DepthEstimator");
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
        Logger::error("Inference failed: " + std::string(e.what()), "DepthEstimator");
        return cv::Mat();
    }
}