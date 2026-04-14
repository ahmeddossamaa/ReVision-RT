#pragma once
#include <onnxruntime_cxx_api.h>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

class DepthEstimator {
private:
    Ort::Env env;
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
    Ort::MemoryInfo memoryInfo;
    Ort::AllocatorWithDefaultOptions allocator;
    
    std::vector<Ort::AllocatedStringPtr> inputNamePtrs;   // Changed
    std::vector<Ort::AllocatedStringPtr> outputNamePtrs;  // Changed
    std::vector<const char*> inputNames;
    std::vector<const char*> outputNames;
    std::vector<int64_t> inputShape;
    
    int inputHeight;
    int inputWidth;
    
    cv::Mat preprocess(const cv::Mat& image);
    cv::Mat postprocess(const std::vector<float>& output, int originalWidth, int originalHeight);
    
public:
    DepthEstimator(const std::string& modelPath);
    ~DepthEstimator() = default;  // Changed - no manual cleanup needed
    
    cv::Mat estimate(const cv::Mat& image);
};