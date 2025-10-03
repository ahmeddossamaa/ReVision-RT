// src/algorithms/motionStatistics.cpp
#include "motionStatistics.hpp"
#include <algorithm>
#include <vector>
#include <cstring>

float MotionStatistics::runningMean = 0.0f;
float MotionStatistics::runningVariance = 0.0f;
float MotionStatistics::runningThreshold = 10.0f;
float MotionStatistics::lambda = 0.951f;

void MotionStatistics::updateStatistics(const cv::Mat& motionMap, int frameCount) {
    if (motionMap.empty()) return;
    
    float frameMean = 0.0f;
    const uchar* ptr = motionMap.ptr<uchar>();  // Back to uchar
    int total = motionMap.rows * motionMap.cols;
    int sampleStep = 4;
    int sampleCount = 0;
    
    for (int i = 0; i < total; i += sampleStep) {
        frameMean += ptr[i] / 255.0f;  // Normalize inline
        sampleCount++;
    }
    frameMean /= sampleCount;  // Now ∈ [0, 1]
    
    // EMA for mean
    float oldMean = runningMean;
    runningMean = lambda * runningMean + (1.0f - lambda) * frameMean;  // ∈ [0, 1]
    
    // EMA for variance
    float deviation = frameMean - oldMean;
    float instantVariance = deviation * deviation;
    runningVariance = lambda * runningVariance + (1.0f - lambda) * instantVariance;  // ∈ [0, 1]
    
    // Threshold update
    if (frameCount % THRESHOLD_UPDATE_INTERVAL == 0) {
        float rawThreshold = calculatePercentile25Fast(motionMap) * 3.0f;  // ∈ [0, 3]
        runningThreshold = lambda * runningThreshold + (1.0f - lambda) * rawThreshold;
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

float MotionStatistics::calculatePercentile25Fast(const cv::Mat& motionMap) {
    int hist[256] = {0};
    const uchar* ptr = motionMap.ptr<uchar>();  // uchar
    int total = motionMap.rows * motionMap.cols;
    
    for (int i = 0; i < total; ++i) {
        hist[ptr[i]]++;  // No conversion
    }
    
    int cumSum = 0;
    int target = total / 4;
    for (int i = 0; i < 256; ++i) {
        cumSum += hist[i];
        if (cumSum >= target) {
            return i / 255.0f;  // Normalize at return
        }
    }
    return 0.0f;
}