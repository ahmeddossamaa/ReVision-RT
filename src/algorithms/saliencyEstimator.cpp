// src/algorithms/saliencyEstimator.cpp
#include "saliencyEstimator.hpp"
#include "../utils/logger.hpp"

SaliencyEstimator::SaliencyEstimator() {
    saliency = cv::saliency::StaticSaliencySpectralResidual::create();
    Logger::info("Saliency estimator initialized", "SaliencyEstimator");
}

cv::Mat SaliencyEstimator::preprocess(const cv::Mat& image) {
    // SpectralResidual works best with specific sizes
    cv::Mat resized;
    cv::resize(image, resized, cv::Size(640, 480));
    return resized;
}

cv::Mat SaliencyEstimator::postprocess(const cv::Mat& saliencyMap) {
    // Normalize to [0, 1]
    cv::Mat normalized;
    cv::normalize(saliencyMap, normalized, 0, 1, cv::NORM_MINMAX, CV_32F);
    return normalized;
}

cv::Mat SaliencyEstimator::estimate(const cv::Mat& image) {
    if (image.empty()) {
        Logger::error("Empty input image", "SaliencyEstimator");
        return cv::Mat();
    }
    
    int originalHeight = image.rows;
    int originalWidth = image.cols;
    
    cv::Mat preprocessed = preprocess(image);
    cv::Mat saliencyMap;
    
    if (!saliency->computeSaliency(preprocessed, saliencyMap)) {
        Logger::error("Failed to compute saliency", "SaliencyEstimator");
        return cv::Mat();
    }
    
    cv::Mat processed = postprocess(saliencyMap);
    
    // Resize to original dimensions
    cv::Mat resized;
    cv::resize(processed, resized, cv::Size(originalWidth, originalHeight));
    
    return resized;
}