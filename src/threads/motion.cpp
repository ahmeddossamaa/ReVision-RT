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
    static bool firstRun = true;
    
    while (running.load()) {
        if (hasNewFrame()) {
            auto start = std::chrono::high_resolution_clock::now();
            
            // Force Sobel on first frame
            if (firstRun) {
                Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
                sobelCounter.store(0);
                firstRun = false;
                Logger::info("Sobel initialized on first frame", "Motion");
            }
            
            // refreshSobel();
            updateMotionMap();
            processMotion();
            lastFrame.store(sharedData.getFrameCounter());
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
            
            static int perfCounter = 0;
            if (++perfCounter % 100 == 0) {
                Logger::info("Motion processing: " + std::to_string(duration.count()) + "μs", "Perf");
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

bool MotionThread::hasNewFrame() const {
    // Skip exactly one frame
    return (sharedData.getFrameCounter() - lastFrame.load()) >= 2;
}

void MotionThread::refreshSobel() {
    // Get variance for adaptive Sobel interval
    float variance = MotionStatistics::getVariance();
    
    // Adaptive Sobel calculation: high variance = more frequent updates
    float normalizedVariance = std::min(1.0f, variance * 10.0f);  // variance now in [0,1], scale by 10 for sensitivity
    int adaptiveInterval = static_cast<int>(60.0f * exp2f(-normalizedVariance * 2.0f));
    
    sobelCounter.fetch_add(1);
    if (sobelCounter.load() >= adaptiveInterval) {
        Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
        sobelCounter.store(0);
        
        Logger::debug("Sobel recalculated at variance=" + std::to_string(variance) + 
                     ", interval=" + std::to_string(adaptiveInterval), "Motion");
    }
}

void MotionThread::updateMotionMap() {
    cv::Mat& gray = sharedData.getGray();
    cv::Mat& previousGray = sharedData.getPreviousGray();
    cv::Mat& motionMap = sharedData.getMotionMap();
    
    if (previousGray.empty() || gray.empty()) return;
    
    if (previousGray.size() == gray.size()) {
        cv::absdiff(gray, previousGray, motionMap);
    }
    
    previousGray = gray.clone();
}

void MotionThread::processMotion() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& pixels = sharedData.getPixels();
    
    if (motionMap.empty() || pixels.empty()) return;
    
    int frameCount = sharedData.getFrameCounter();
    MotionStatistics::updateStatistics(motionMap, frameCount);
    
    float variance = MotionStatistics::getVariance();
    float thresholdRaw = MotionStatistics::getThreshold();  // [0, 255]
    float threshold = thresholdRaw / 255.0f;  // NORMALIZE: [0, 1]
    
    float alpha = MotionParameters::calculateAlpha(variance);
    float beta = MotionParameters::calculateBeta(alpha);
    float gamma = MotionParameters::calculateGamma(variance);
    
    int w = sharedData.getWidth();
    int h = sharedData.getHeight();
    
    const uchar* motionPtr = motionMap.ptr<uchar>();
    int stride = motionMap.cols;
    
    constexpr float MOTION_GAIN = 1.0f;
    constexpr float MOTION_CAP = 2.0f;
    constexpr float RESIDUE_CAP = 1.0f;
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float motionValue = motionPtr[y * stride + x] / 255.0f;  // [0,1]
            PixelCore& pixel = pixels[x][y];
            
            // float hasMotion = (motionValue > threshold) ? 1.0f : 0.0f;  // Now correct comparison
            float scaledMotion = motionValue * MOTION_GAIN;
            
            pixel.currentMotion = std::min(MOTION_CAP, 
                                          pixel.currentMotion * alpha + scaledMotion);
            pixel.motionResidue = std::min(RESIDUE_CAP, 
                                          pixel.motionResidue * beta + scaledMotion * gamma);

            if (scaledMotion > 0) {
                pixel.importanceBase = std::max(pixel.importanceBase, pixel.importanceBase - scaledMotion * gamma);
            }
            
            pixel.importanceCurrent = pixel.importanceBase + 
                                     pixel.currentMotion + 
                                     pixel.motionResidue;

            
            pixel.smoothedImportance = SMOOTH_LAMBDA * pixel.smoothedImportance + (1.0f - SMOOTH_LAMBDA) * pixel.importanceCurrent;
            
            // Validation check (use raw values)
            float motionValueRaw = motionPtr[y * stride + x];
            if (
                motionValueRaw > thresholdRaw && 
                !sharedData.getValidity()[pixel.originalX][pixel.originalY]
            ) {
                sharedData.queuePixelForValidation(&pixel);
            }
        }
    }
    
    // Debug logging
    static int debugCounter = 0;
    if (++debugCounter % 30 == 0) {
        int midX = w / 2;
        int midY = h / 2;
        
        PixelCore& staticPixel = pixels[10][10];
        PixelCore& centerPixel = pixels[midX][midY];
        
        Logger::info("Static[10,10]: base=" + std::to_string(staticPixel.importanceBase) +
                     ", motion=" + std::to_string(staticPixel.currentMotion) +
                     ", residue=" + std::to_string(staticPixel.motionResidue) +
                     ", final=" + std::to_string(staticPixel.importanceCurrent), "Debug");
        
        Logger::info("Center[" + std::to_string(midX) + "," + std::to_string(midY) + 
                     "]: base=" + std::to_string(centerPixel.importanceBase) +
                     ", motion=" + std::to_string(centerPixel.currentMotion) +
                     ", residue=" + std::to_string(centerPixel.motionResidue) +
                     ", final=" + std::to_string(centerPixel.importanceCurrent), "Debug");
        
        Logger::info("Sobel counter: " + std::to_string(sobelCounter.load()) + 
                     ", Variance: " + std::to_string(variance) +
                     ", Threshold (norm): " + std::to_string(threshold), "Debug");
    }
}