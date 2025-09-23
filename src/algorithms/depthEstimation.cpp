#include "depthEstimation.hpp"
#include "../utils/logger.hpp"
#include "normalization.hpp"
#include <filesystem>

// Static member initialization
cv::dnn::Net DepthEstimation::depthNet;
bool DepthEstimation::modelLoaded = false;
std::string DepthEstimation::modelPath = "";

bool DepthEstimation::loadModel(const std::string& path) {
    if (modelLoaded && modelPath == path) {
        Logger::debug("Depth model already loaded from " + path, "DepthEstimation");
        return true;
    }
    
    if (!std::filesystem::exists(path)) {
        Logger::error("Depth model file not found: " + path, "DepthEstimation");
        Logger::info("Please ensure DepthAnything-V2 ONNX model is in data/models/", "DepthEstimation");
        return false;
    }
    
    try {
        Logger::info("Loading depth estimation model from " + path, "DepthEstimation");
        depthNet = cv::dnn::readNetFromONNX(path);
        
        if (depthNet.empty()) {
            Logger::error("Failed to load ONNX model: empty network", "DepthEstimation");
            return false;
        }
        
        // Set backend and target
        if (cv::cuda::getCudaEnabledDeviceCount() > 0) {
            depthNet.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
            depthNet.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
            Logger::info("Using CUDA backend for depth estimation", "DepthEstimation");
        } else {
            depthNet.setPreferableBackend(cv::dnn::DNN_BACKEND_OPENCV);
            depthNet.setPreferableTarget(cv::dnn::DNN_TARGET_CPU);
            Logger::info("Using CPU backend for depth estimation", "DepthEstimation");
        }
        
        modelLoaded = true;
        modelPath = path;
        Logger::info("Depth model loaded successfully", "DepthEstimation");
        return true;
        
    } catch (const cv::Exception& e) {
        Logger::error("OpenCV exception loading depth model: " + std::string(e.what()), "DepthEstimation");
        modelLoaded = false;
        return false;
    } catch (const std::exception& e) {
        Logger::error("Exception loading depth model: " + std::string(e.what()), "DepthEstimation");
        modelLoaded = false;
        return false;
    }
}

void DepthEstimation::calculateDepthMap(const cv::Mat& frame, cv::Mat& depthMap) {
    if (!validateInput(frame)) {
        Logger::warn("Invalid input frame for depth estimation", "DepthEstimation");
        depthMap = cv::Mat::zeros(frame.size(), CV_32F);
        return;
    }
    
    if (!modelLoaded) {
        Logger::warn("Depth model not loaded, attempting to load default", "DepthEstimation");
        if (!loadModel()) {
            Logger::error("Failed to load depth model", "DepthEstimation");
            depthMap = cv::Mat::zeros(frame.size(), CV_32F);
            return;
        }
    }
    
    try {
        Logger::debug("Calculating depth map for " + std::to_string(frame.cols) + "x" + 
                     std::to_string(frame.rows) + " frame", "DepthEstimation");
        
        cv::Mat blob;
        preprocessFrame(frame, blob);
        
        // Set input to network
        depthNet.setInput(blob);
        
        // Forward pass
        cv::Mat output = depthNet.forward();
        
        if (output.empty()) {
            Logger::error("Empty output from depth network", "DepthEstimation");
            depthMap = cv::Mat::zeros(frame.size(), CV_32F);
            return;
        }
        
        // Post-process to get final depth map
        postprocessDepth(output, depthMap, frame.size());
        
        Logger::debug("Depth map calculation completed", "DepthEstimation");
        
    } catch (const cv::Exception& e) {
        Logger::error("OpenCV exception during depth inference: " + std::string(e.what()), "DepthEstimation");
        depthMap = cv::Mat::zeros(frame.size(), CV_32F);
    } catch (const std::exception& e) {
        Logger::error("Exception during depth inference: " + std::string(e.what()), "DepthEstimation");
        depthMap = cv::Mat::zeros(frame.size(), CV_32F);
    }
}

void DepthEstimation::releaseModel() {
    if (modelLoaded) {
        depthNet = cv::dnn::Net();
        modelLoaded = false;
        modelPath = "";
        Logger::info("Depth model released", "DepthEstimation");
    }
}

void DepthEstimation::preprocessFrame(const cv::Mat& input, cv::Mat& blob) {
    cv::Mat preprocessed;
    
    // Convert BGR to RGB if needed
    if (input.channels() == 3) {
        cv::cvtColor(input, preprocessed, cv::COLOR_BGR2RGB);
    } else {
        preprocessed = input.clone();
    }
    
    // DepthAnything-V2 typically expects 518x518 input
    cv::Size targetSize(384, 384);
    
    // Create blob with normalization
    // Mean: [0.485, 0.456, 0.406], Std: [0.229, 0.224, 0.225] (ImageNet stats)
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
    // blob shape is [1, 3, 518, 518]
    std::vector<cv::Mat> channels;
    cv::dnn::imagesFromBlob(blob, channels);
    
    for (int i = 0; i < 3; ++i) {
        channels[i] = (channels[i] - mean[i]) / std[i];
    }
    
    blob = cv::dnn::blobFromImages(channels);
    
    Logger::debug("Preprocessed frame to blob: " + std::to_string(blob.size[2]) + "x" + 
                 std::to_string(blob.size[3]), "DepthEstimation");
}

void DepthEstimation::postprocessDepth(const cv::Mat& output, cv::Mat& depthMap, const cv::Size& originalSize) {
    cv::Mat rawDepth;
    
    if (output.dims == 4) {
        // ONNX output is [1, 1, H, W] - extract the H×W part
        // Create 2D view of the data
        int height = output.size[2];
        int width = output.size[3];
        
        // Copy data from 4D tensor to 2D Mat
        rawDepth = cv::Mat(height, width, CV_32F);
        std::memcpy(rawDepth.data, output.ptr<float>(), height * width * sizeof(float));
        
    } else if (output.dims == 3) {
        // Handle 3D tensor [1, H, W]
        int height = output.size[1];
        int width = output.size[2];
        
        rawDepth = cv::Mat(height, width, CV_32F);
        std::memcpy(rawDepth.data, output.ptr<float>(), height * width * sizeof(float));
        
    } else if (output.dims == 2) {
        // Already 2D [H, W]
        rawDepth = output.clone();
    } else {
        Logger::error("Unexpected ONNX output dimensions: " + std::to_string(output.dims), "DepthEstimation");
        depthMap = cv::Mat::zeros(originalSize, CV_32F);
        return;
    }
    
    // Resize to original frame dimensions
    if (rawDepth.size() != originalSize) {
        cv::resize(rawDepth, depthMap, originalSize, 0, 0, cv::INTER_LINEAR);
    } else {
        depthMap = rawDepth.clone();
    }
    
    // Ensure proper type
    if (depthMap.type() != CV_32F) {
        depthMap.convertTo(depthMap, CV_32F);
    }
    
    // SINGLE normalization point - guaranteed [0,1] output
    Normalization::normalize(depthMap, Normalization::Strategy::MIN_MAX);
    
    // Invert depth for importance (closer objects = higher values)
    depthMap = 1.0f - depthMap;
    
    Logger::debug("Depth map post-processed to " + std::to_string(depthMap.cols) + "x" + 
                 std::to_string(depthMap.rows) + ", normalized to [0,1]", "DepthEstimation");
}

bool DepthEstimation::validateInput(const cv::Mat& frame) {
    if (frame.empty()) {
        Logger::warn("Empty frame provided to depth estimation", "DepthEstimation");
        return false;
    }
    
    if (frame.channels() != 1 && frame.channels() != 3) {
        Logger::warn("Invalid number of channels: " + std::to_string(frame.channels()), "DepthEstimation");
        return false;
    }
    
    if (frame.cols < 32 || frame.rows < 32) {
        Logger::warn("Frame too small for depth estimation: " + std::to_string(frame.cols) + "x" + 
                    std::to_string(frame.rows), "DepthEstimation");
        return false;
    }
    
    return true;
}