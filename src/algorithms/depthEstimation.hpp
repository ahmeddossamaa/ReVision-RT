#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include "../core/data.hpp"

class DepthEstimation {
private:
    static cv::dnn::Net depthNet;
    static bool modelLoaded;
    static std::string modelPath;
    
public:
    static bool loadModel(const std::string& modelPath = "../data/models/depth.onnx");
    static void calculateDepthMap(const cv::Mat& frame, cv::Mat& depthMap);
    static bool isModelLoaded() { return modelLoaded; }
    static void releaseModel();
    
private:
    static void preprocessFrame(const cv::Mat& input, cv::Mat& blob);
    static void postprocessDepth(const cv::Mat& output, cv::Mat& depthMap, const cv::Size& originalSize);
    static bool validateInput(const cv::Mat& frame);
};