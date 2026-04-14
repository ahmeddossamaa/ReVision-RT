// src/algorithms/u2netEstimator.hpp
#pragma once
#include <onnxruntime_cxx_api.h>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

class U2NetEstimator {
private:
    Ort::Env env;
    Ort::SessionOptions sessionOptions;
    std::unique_ptr<Ort::Session> session;
    Ort::MemoryInfo memoryInfo;
    Ort::AllocatorWithDefaultOptions allocator;
    
    std::vector<Ort::AllocatedStringPtr> inputNamePtrs;
    std::vector<Ort::AllocatedStringPtr> outputNamePtrs;
    std::vector<const char*> inputNames;
    std::vector<const char*> outputNames;
    std::vector<int64_t> inputShape;
    
    int inputHeight = 320;
    int inputWidth = 320;
    
    cv::Mat preprocess(const cv::Mat& image);
    cv::Mat postprocess(const std::vector<float>& output, int originalWidth, int originalHeight);
    
public:
    U2NetEstimator(const std::string& modelPath);
    ~U2NetEstimator() = default;
    
    cv::Mat estimate(const cv::Mat& image);
};