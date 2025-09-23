#include "saliencyDetection.hpp"
#include "../utils/logger.hpp"
#include "normalization.hpp"
#include <filesystem>

// Static member initialization
cv::dnn::Net SaliencyDetection::saliencyNet;
bool SaliencyDetection::modelLoaded = false;
std::string SaliencyDetection::modelPath = "";

bool SaliencyDetection::loadModel(const std::string& path) {
    if (modelLoaded && modelPath == path) {
        Logger::debug("Saliency model already loaded from " + path, "SaliencyDetection");
        return true;
    }
    
    if (!std::filesystem::exists(path)) {
        Logger::error("Saliency model file not found: " + path, "SaliencyDetection");
        Logger::info("Please ensure U2Net ONNX model is in data/models/", "SaliencyDetection");
        return false;
    }
    
    try {
        Logger::info("Loading saliency detection model from " + path, "SaliencyDetection");
        saliencyNet = cv::dnn::readNetFromONNX(path);
        
        if (saliencyNet.empty()) {
            Logger::error("Failed to load ONNX model: empty network", "SaliencyDetection");
            return false;
        }
        
        // Set backend and target
        if (cv::cuda::getCudaEnabledDeviceCount() > 0) {
            saliencyNet.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
            saliencyNet.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
            Logger::info("Using CUDA backend for saliency detection", "SaliencyDetection");
        } else {
            saliencyNet.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            saliencyNet.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
            Logger::info("Using CPU backend for saliency detection", "SaliencyDetection");
        }
        
        modelLoaded = true;
        modelPath = path;
        Logger::info("Saliency model loaded successfully", "SaliencyDetection");
        return true;
        
    } catch (const cv::Exception& e) {
        Logger::error("OpenCV exception loading saliency model: " + std::string(e.what()), "SaliencyDetection");
        modelLoaded = false;
        return false;
    } catch (const std::exception& e) {
        Logger::error("Exception loading saliency model: " + std::string(e.what()), "SaliencyDetection");
        modelLoaded = false;
        return false;
    }
}

void SaliencyDetection::calculateSaliencyMap(const cv::Mat& frame, cv::Mat& saliencyMap) {
    if (!validateInput(frame)) {
        Logger::warn("Invalid input frame for saliency detection", "SaliencyDetection");
        saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
        return;
    }
    
    if (!modelLoaded) {
        Logger::warn("Saliency model not loaded, attempting to load default", "SaliencyDetection");
        if (!loadModel()) {
            Logger::error("Failed to load saliency model", "SaliencyDetection");
            saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
            return;
        }
    }
    
    try {
        Logger::debug("Calculating saliency map for " + std::to_string(frame.cols) + "x" + 
                     std::to_string(frame.rows) + " frame", "SaliencyDetection");
        
        cv::Mat blob;
        preprocessFrame(frame, blob);
        
        // Set input to network
        saliencyNet.setInput(blob);
        
        // Forward pass
        cv::Mat output = saliencyNet.forward();
        
        if (output.empty()) {
            Logger::error("Empty output from saliency network", "SaliencyDetection");
            saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
            return;
        }
        
        // Post-process to get final saliency map
        postprocessSaliency(output, saliencyMap, frame.size());
        
        // Enhance boundaries as in your Python code
        enhanceBoundaries(saliencyMap);
        
        // SINGLE normalization point - guaranteed [0,1] output
        Normalization::normalize(saliencyMap, Normalization::Strategy::MIN_MAX);
        
        Logger::debug("Saliency map calculation completed", "SaliencyDetection");
        
    } catch (const cv::Exception& e) {
        Logger::error("OpenCV exception during saliency inference: " + std::string(e.what()), "SaliencyDetection");
        saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
    } catch (const std::exception& e) {
        Logger::error("Exception during saliency inference: " + std::string(e.what()), "SaliencyDetection");
        saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
    }
}

void SaliencyDetection::releaseModel() {
    if (modelLoaded) {
        saliencyNet = cv::dnn::Net();
        modelLoaded = false;
        modelPath = "";
        Logger::info("Saliency model released", "SaliencyDetection");
    }
}

void SaliencyDetection::preprocessFrame(const cv::Mat& input, cv::Mat& blob) {
    cv::Mat preprocessed;
    
    // Convert BGR to RGB if needed
    if (input.channels() == 3) {
        cv::cvtColor(input, preprocessed, cv::COLOR_BGR2RGB);
    } else if (input.channels() == 1) {
        cv::cvtColor(input, preprocessed, cv::COLOR_GRAY2RGB);
    } else {
        preprocessed = input.clone();
    }
    
    // U2Net typically expects 320x320 input
    cv::Size targetSize(320, 320);
    
    // Create blob with ImageNet normalization
    // Mean: [0.485, 0.456, 0.406], Std: [0.229, 0.224, 0.225]
    cv::Scalar mean(0.485, 0.456, 0.406);
    cv::Scalar std(0.229, 0.224, 0.225);
    
    blob = cv::dnn::blobFromImage(
        preprocessed,
        1.0 / 255.0,      // Scale factor
        targetSize,       // Size
        cv::Scalar(),     // Mean subtraction (will apply custom mean below)
        true,             // swapRB (RGB to BGR)
        false,            // crop
        CV_32F            // ddepth
    );
    
    // Apply ImageNet normalization manually
    // blob shape is [1, 3, 320, 320]
    std::vector<cv::Mat> channels;
    cv::dnn::imagesFromBlob(blob, channels);
    
    for (int i = 0; i < 3; ++i) {
        channels[i] = (channels[i] - mean[i]) / std[i];
    }
    
    blob = cv::dnn::blobFromImages(channels);
    
    Logger::debug("Preprocessed frame to blob: " + std::to_string(blob.size[2]) + "x" + 
                 std::to_string(blob.size[3]), "SaliencyDetection");
}

void SaliencyDetection::postprocessSaliency(const cv::Mat& output, cv::Mat& saliencyMap, const cv::Size& originalSize) {
    cv::Mat rawSaliency;
    
    if (output.dims == 4) {
        // ONNX output is [1, 1, H, W] - extract the H×W part
        int height = output.size[2];
        int width = output.size[3];
        
        rawSaliency = cv::Mat(height, width, CV_32F);
        std::memcpy(rawSaliency.data, output.ptr<float>(), height * width * sizeof(float));
        
    } else if (output.dims == 3) {
        // Handle 3D tensor [1, H, W]
        int height = output.size[1];
        int width = output.size[2];
        
        rawSaliency = cv::Mat(height, width, CV_32F);
        std::memcpy(rawSaliency.data, output.ptr<float>(), height * width * sizeof(float));
        
    } else if (output.dims == 2) {
        // Already 2D [H, W]
        rawSaliency = output.clone();
    } else {
        Logger::error("Unexpected ONNX output dimensions: " + std::to_string(output.dims), "SaliencyDetection");
        saliencyMap = cv::Mat::zeros(originalSize, CV_32F);
        return;
    }
    
    // Resize to original frame dimensions
    if (rawSaliency.size() != originalSize) {
        cv::resize(rawSaliency, saliencyMap, originalSize, 0, 0, cv::INTER_LINEAR);
    } else {
        saliencyMap = rawSaliency.clone();
    }
    
    // Ensure proper type
    if (saliencyMap.type() != CV_32F) {
        saliencyMap.convertTo(saliencyMap, CV_32F);
    }
    
    Logger::debug("Saliency map post-processed to " + std::to_string(saliencyMap.cols) + "x" + 
                 std::to_string(saliencyMap.rows), "SaliencyDetection");
}

void SaliencyDetection::enhanceBoundaries(cv::Mat& saliencyMap) {
    // Replicate the boundary enhancement from your Python code
    // Convert to 8-bit for morphological operations
    cv::Mat saliency8bit;
    saliencyMap.convertTo(saliency8bit, CV_8UC1, 255.0);
    
    // Create kernel for dilation (equivalent to np.ones((10, 10)))
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(10, 10));
    
    // Dilate to add extra boundary
    cv::Mat dilated;
    cv::dilate(saliency8bit, dilated, kernel, cv::Point(-1, -1), 2);
    
    // Combine original with dilated boundary (equivalent to np.maximum)
    cv::Mat enhanced;
    cv::max(saliency8bit, dilated, enhanced);
    
    // Convert back to float
    enhanced.convertTo(saliencyMap, CV_32F, 1.0/255.0);
    
    Logger::debug("Boundary enhancement applied to saliency map", "SaliencyDetection");
}

bool SaliencyDetection::validateInput(const cv::Mat& frame) {
    if (frame.empty()) {
        Logger::warn("Empty frame provided to saliency detection", "SaliencyDetection");
        return false;
    }
    
    if (frame.channels() != 1 && frame.channels() != 3) {
        Logger::warn("Invalid number of channels: " + std::to_string(frame.channels()), "SaliencyDetection");
        return false;
    }
    
    if (frame.cols < 32 || frame.rows < 32) {
        Logger::warn("Frame too small for saliency detection: " + std::to_string(frame.cols) + "x" + 
                    std::to_string(frame.rows), "SaliencyDetection");
        return false;
    }
    
    return true;
}