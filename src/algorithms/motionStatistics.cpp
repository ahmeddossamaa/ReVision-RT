// src/algorithms/motionStatistics.cpp
#include "motionStatistics.hpp"
#include <algorithm>
#include <vector>

float MotionStatistics::runningMean = 0.0f;
float MotionStatistics::runningVariance = 0.0f;
float MotionStatistics::runningThreshold = 10.0f;
float MotionStatistics::lambda = 0.951f;

void MotionStatistics::updateStatistics(const cv::Mat& motionMap, int frameCount) {
    if (motionMap.empty()) return;
    
    float frameMean = cv::mean(motionMap)[0];
    
    float oldMean = runningMean;
    runningMean = lambda * runningMean + (1.0f - lambda) * frameMean;
    
    float deviation = frameMean - runningMean;
    runningVariance = lambda * runningVariance + (1.0f - lambda) * (deviation * deviation);
    
    if (frameCount % THRESHOLD_UPDATE_INTERVAL == 0) {
        float rawThreshold = calculatePercentile25(motionMap) * 3.0f;
        runningThreshold = lambda * runningThreshold + (1.0f - lambda) * rawThreshold;
    } else {
        runningThreshold = lambda * runningThreshold + (1.0f - lambda) * runningThreshold;
    }
}

float MotionStatistics::getMean() {
    return runningMean;
}

float MotionStatistics::getVariance() {
    return runningVariance;
}

float MotionStatistics::getThreshold() {
    return runningThreshold;
}

float MotionStatistics::calculatePercentile25(const cv::Mat& motionMap) {
    std::vector<uchar> values;
    values.reserve(motionMap.rows * motionMap.cols);
    
    const uchar* ptr = motionMap.ptr<uchar>();
    for (int i = 0; i < motionMap.rows * motionMap.cols; ++i) {
        values.push_back(ptr[i]);
    }
    
    std::nth_element(values.begin(), values.begin() + values.size()/4, values.end());
    return values[values.size()/4];
}