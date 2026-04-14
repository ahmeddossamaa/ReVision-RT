// src/algorithms/motionStatistics.hpp
#pragma once
#include <opencv2/opencv.hpp>

class MotionStatistics {
private:
    static float runningMean;
    static float runningVariance;
    static float runningThreshold;
    static float lambda;
    static constexpr int THRESHOLD_UPDATE_INTERVAL = 30;

public:
    static void updateStatistics(const cv::Mat& motionMap, int frameCount);
    static float getMean();
    static float getVariance();
    static float getThreshold();
    
private:
    static float calculatePercentile25(const cv::Mat& motionMap);
    // src/algorithms/motionStatistics.hpp - add this declaration
    static float calculatePercentile25Fast(const cv::Mat& motionMap);
};