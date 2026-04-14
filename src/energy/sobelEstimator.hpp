// src/algorithms/sobelEstimator.hpp
#pragma once
#include <opencv2/opencv.hpp>

class SobelEstimator {
public:
    SobelEstimator() = default;
    cv::Mat estimate(const cv::Mat& image);
};