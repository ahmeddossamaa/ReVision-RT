// src/algorithms/saliencyEstimator.hpp
#pragma once
#include <opencv2/opencv.hpp>
#include <opencv2/saliency.hpp>
#include <string>

class SaliencyEstimator {
private:
    cv::Ptr<cv::saliency::StaticSaliencySpectralResidual> saliency;
    
    cv::Mat preprocess(const cv::Mat& image);
    cv::Mat postprocess(const cv::Mat& saliencyMap);
    
public:
    SaliencyEstimator();
    cv::Mat estimate(const cv::Mat& image);
};