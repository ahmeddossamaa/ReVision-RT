// src/threads/motion.cpp
#include "motion.hpp"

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

void MotionThread::runLoop() {
    while (running.load()) {
        if (hasNewFrame()) {
            updateMotionMap();
            updateEnergyFromMotion();
            
            lastProcessedFrame.store(sharedData.getFrameCounter());
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

bool MotionThread::hasNewFrame() const {
    return sharedData.getFrameCounter() > lastProcessedFrame.load();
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

void MotionThread::updateEnergyFromMotion() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& pixels = sharedData.getPixels();
    
    if (motionMap.empty() || pixels.empty()) return;
    
    int w = sharedData.getWidth();
    int h = sharedData.getHeight();
    const uchar* motionPtr = motionMap.ptr<uchar>();
    int stride = motionMap.cols;
    
    // Calculate adaptive noise threshold
    std::vector<uchar> motionValues;
    motionValues.reserve(w * h);
    for (int i = 0; i < w * h; ++i) {
        motionValues.push_back(motionPtr[i]);
    }
    
    std::nth_element(motionValues.begin(), motionValues.begin() + motionValues.size()/4, motionValues.end());
    float noiseFloor = motionValues[motionValues.size()/4];
    float adaptiveThreshold = noiseFloor * 3.0f;
    
    // Calculate motion scale relative to importance range
    float avgImportanceBase = 50.0f; // TODO: Calculate from actual data
    float motionScale = avgImportanceBase / 255.0f;
    
    constexpr float currentDecay = 0.85f;
    constexpr float residueDecay = 0.95f;
    constexpr float residueGain = 0.2f;
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            PixelCore& pixel = pixels[x][y];
            
            float motionValue = motionPtr[y * stride + x];
            
            // Branchless motion processing with adaptive threshold
            float hasMotion = (motionValue > adaptiveThreshold) ? 1.0f : 0.0f;
            float scaledMotion = motionValue * motionScale * hasMotion;
            
            pixel.currentMotion = pixel.currentMotion * currentDecay + scaledMotion;
            pixel.motionResidue = pixel.motionResidue * residueDecay + scaledMotion * residueGain;
            pixel.importanceCurrent = pixel.importanceBase + pixel.currentMotion + pixel.motionResidue;
        }
    }
}

void MotionThread::scanForRevalidation() {
    // Future implementation for seam revalidation
}