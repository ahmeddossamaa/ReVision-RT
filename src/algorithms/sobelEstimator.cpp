// src/algorithms/sobelEstimator.cpp
#include "sobelEstimator.hpp"
#include "../utils/logger.hpp"

cv::Mat SobelEstimator::estimate(const cv::Mat& image) {
    if (image.empty()) {
        Logger::error("Empty input image", "SobelEstimator");
        return cv::Mat();
    }
    
    // Convert to grayscale if needed
    cv::Mat gray;
    if (image.channels() == 3) {
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    } else {
        gray = image.clone();
    }
    
    // Calculate Sobel gradients
    cv::Mat gradX, gradY;
    cv::Sobel(gray, gradX, CV_32F, 1, 0, 3);
    cv::Sobel(gray, gradY, CV_32F, 0, 1, 3);
    
    // Compute magnitude
    cv::Mat gradientMap;
    cv::magnitude(gradX, gradY, gradientMap);
    
    // Normalize to [0, 1]
    cv::normalize(gradientMap, gradientMap, 0, 1, cv::NORM_MINMAX);
    
    return gradientMap;
}