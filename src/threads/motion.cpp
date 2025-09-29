// src/threads/motion.cpp
#include "motion.hpp"
#include "../algorithms/motionFusion.hpp"
#include "../algorithms/motionParameters.hpp"
#include "../algorithms/motionStatistics.hpp"
#include "../algorithms/sobel.hpp"
#include "../utils/logger.hpp"

MotionThread::MotionThread(SharedData& data) : sharedData(data) {}

MotionThread::~MotionThread() {
    stop();
}

void MotionThread::start() {
    if (running.load()) return;
    
    running.store(true);
    workerThread = std::thread(&MotionThread::runLoop, this);
    Logger::info("Motion thread started", "Motion");
}

void MotionThread::stop() {
    if (!running.load()) return;
    
    running.store(false);
    if (workerThread.joinable()) {
        workerThread.join();
    }
    Logger::info("Motion thread stopped", "Motion");
}

bool MotionThread::isRunning() const {
    return running.load();
}

void MotionThread::runLoop() {
    while (running.load()) {
        if (hasNewFrame()) {
            Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
            updateMotionMap();
            processMotion();
            lastFrame.store(sharedData.getFrameCounter());
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

bool MotionThread::hasNewFrame() const {
    return sharedData.getFrameCounter() > lastFrame.load() + 1;
}

void MotionThread::updateMotionMap() {
    cv::Mat& gray = sharedData.getGray();
    cv::Mat& previousGray = sharedData.getPreviousGray();
    cv::Mat& motionMap = sharedData.getMotionMap();
    
    if (previousGray.empty() || gray.empty()) return;
    
    {
        std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
        cv::absdiff(gray, previousGray, motionMap);
        previousGray = gray.clone();
    }
}

// src/threads/motion.cpp - Updated processMotion
void MotionThread::processMotion() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& pixels = sharedData.getPixels();
    auto& validity = sharedData.getValidity();
    
    if (motionMap.empty() || pixels.empty()) return;
    
    int frameCount = sharedData.getFrameCounter();
    
    MotionStatistics::updateStatistics(motionMap, frameCount);
    
    float variance = MotionStatistics::getVariance();
    float threshold = MotionStatistics::getThreshold();
    
    float alpha = MotionParameters::calculateAlpha(variance);
    float beta = MotionParameters::calculateBeta(alpha);
    float gamma = MotionParameters::calculateGamma(variance);
    
    // ADD LOGGING HERE (every 30 frames to avoid spam)
    // if (frameCount % 30 == 0) {
    //     Logger::info("σ²=" + std::to_string(variance) + 
    //                  ", α=" + std::to_string(alpha) + 
    //                  ", β=" + std::to_string(beta) + 
    //                  ", γ=" + std::to_string(gamma) + 
    //                  ", τ=" + std::to_string(threshold), "MotionParams");
    // }
    
    int w = sharedData.getWidth();
    int h = sharedData.getHeight();
    const uchar* motionPtr = motionMap.ptr<uchar>();
    int stride = motionMap.cols;
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float motionValue = motionPtr[y * stride + x];
            
            if (motionValue > threshold && !validity[x][y]) {
                sharedData.queuePixelForValidation(&pixels[x][y]);
            }
        }
    }
    
    MotionFusion::updatePixelMotion(pixels, motionMap, alpha, beta, gamma, threshold);
}