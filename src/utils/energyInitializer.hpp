// src/utils/energyInitializer.hpp
#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include "../core/data.hpp"

class EnergyInitializer {
private:
    std::string depthModelPath;
    std::string saliencyModelPath;
    bool useFullPipeline;
    
public:
    EnergyInitializer(
        const std::string& depthModel = "../data/models/depth_anything_v2_vits.onnx",
        const std::string& saliencyModel = "../data/models/u2net.onnx",
        bool fullPipeline = true
    );
    
    // Initialize energy for the first frame
    bool initialize(const cv::Mat& frame, SharedData& sharedData);
    
    // Fallback to simple Sobel if models unavailable
    bool initializeSimple(const cv::Mat& frame, SharedData& sharedData);
};