#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include "../core/data.hpp"

class SaliencyDetection {
private:
    static cv::dnn::Net saliencyNet;
    static bool modelLoaded;
    static std::string modelPath;
    
public:
    static bool loadModel(const std::string& modelPath = "../data/models/u2net.onnx");
    static void calculateSaliencyMap(const cv::Mat& frame, cv::Mat& saliencyMap);
    static bool isModelLoaded() { return modelLoaded; }
    static void releaseModel();
    
private:
    static void preprocessFrame(const cv::Mat& input, cv::Mat& blob);
    static void postprocessSaliency(const cv::Mat& output, cv::Mat& saliencyMap, const cv::Size& originalSize);
    static void enhanceBoundaries(cv::Mat& saliencyMap);
    static bool validateInput(const cv::Mat& frame);
};