// src/threads/motion.cpp
#include "motion.hpp"
#include "../algorithms/motionFusion.hpp"
#include "../algorithms/motionParameters.hpp"
#include "../algorithms/motionStatistics.hpp"
#include "../algorithms/sobel.hpp"
#include "../utils/logger.hpp"

namespace {
    constexpr float MOTION_GAIN = 1.0f;
    constexpr float MOTION_CAP = 2.0f;
    constexpr float RESIDUE_CAP = 1.0f;
}

MotionThread::MotionThread(SharedData& data) : sharedData(data) {
    setTickRate(Config::get().frequencies.motion_fps);
}

MotionThread::~MotionThread() {
    stop();
}

// spawns the motion processing thread
void MotionThread::start() {
    if (running.load()) return;
    running.store(true);
    workerThread = std::thread(&MotionThread::runLoop, this);
    Logger::info("Motion thread started", "Motion");
}

// main loop that updates motion map and processes pixels each tick
void MotionThread::runLoop() {
    while (running.load()) {
        if (!shouldTick()) {
            std::this_thread::sleep_for(std::chrono::microseconds(16));
            continue;
        }
        updateMotionMap();
        processMotion();
    }
}

// checks if at least 2 frames have passed since last processing
bool MotionThread::hasNewFrame() const {
    return (sharedData.getFrameCounter() - lastFrame.load()) >= 2;
}

// recalculates sobel energy at adaptive intervals based on motion variance
void MotionThread::refreshSobel() {
    float variance = MotionStatistics::getVariance();
    float normalizedVariance = std::min(1.0f, variance * 10.0f);
    int adaptiveInterval = static_cast<int>(60.0f * exp2f(-normalizedVariance * 2.0f));
    
    sobelCounter.fetch_add(1);
    if (sobelCounter.load() >= adaptiveInterval) {
        Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
        sobelCounter.store(0);
        Logger::debug("Sobel recalculated at variance=" + std::to_string(variance) + 
                     ", interval=" + std::to_string(adaptiveInterval), "Motion");
    }
}

// computes frame difference between current and previous grayscale frames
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

// reads raw motion value from motion map at given coordinates
float MotionThread::getMotionValueRaw(const uchar* motionPtr, int stride, int x, int y) {
    return static_cast<float>(motionPtr[y * stride + x]);
}

// normalizes raw motion value to [0,1] range
float MotionThread::normalizeMotion(float rawValue) {
    return rawValue / 255.0f;
}

// applies exponential decay and accumulates new motion contribution
float MotionThread::decayAndAccumulate(float current, float newValue, float decayFactor, float cap) {
    return std::min(cap, current * decayFactor + newValue);
}

// updates pixel's current motion with decay
void MotionThread::updateCurrentMotion(PixelCore& pixel, float scaledMotion, float alpha) {
    pixel.currentMotion = decayAndAccumulate(pixel.currentMotion, scaledMotion, alpha, MOTION_CAP);
}

// updates pixel's motion residue with decay
void MotionThread::updateMotionResidue(PixelCore& pixel, float scaledMotion, float beta, float gamma) {
    pixel.motionResidue = decayAndAccumulate(pixel.motionResidue, scaledMotion * gamma, beta, RESIDUE_CAP);
}

// computes final importance by combining base, motion, and residue
void MotionThread::updateImportance(PixelCore& pixel) {
    pixel.importanceCurrent = pixel.importanceBase + pixel.currentMotion + pixel.motionResidue;
}

// checks if pixel needs validation and queues it if motion exceeds threshold
void MotionThread::checkAndQueueForValidation(PixelCore& pixel, float motionRaw, float thresholdRaw) {
    if (motionRaw > thresholdRaw && 
        !sharedData.getValidity()[pixel.originalX][pixel.originalY]) {
        sharedData.queuePixelForValidation(&pixel);
    }
}

// processes single pixel: updates motion values, importance, and validation
void MotionThread::processPixel(PixelCore& pixel, float motionRaw, float thresholdRaw,
                                 float alpha, float beta, float gamma) {
    float motionNorm = normalizeMotion(motionRaw);
    float scaledMotion = motionNorm * MOTION_GAIN;
    
    updateCurrentMotion(pixel, scaledMotion, alpha);
    updateMotionResidue(pixel, scaledMotion, beta, gamma);
    updateImportance(pixel);
    checkAndQueueForValidation(pixel, motionRaw, thresholdRaw);
}

// iterates over all pixels and processes their motion
void MotionThread::processAllPixels(const uchar* motionPtr, int stride, int w, int h,
                                     float thresholdRaw, float alpha, float beta, float gamma) {
    auto& pixels = sharedData.getPixels();
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float motionRaw = getMotionValueRaw(motionPtr, stride, x, y);
            processPixel(pixels[x][y], motionRaw, thresholdRaw, alpha, beta, gamma);
        }
    }
}

// main motion processing: updates stats, computes params, processes all pixels
void MotionThread::processMotion() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& pixels = sharedData.getPixels();
    
    if (motionMap.empty() || pixels.empty()) return;
    
    MotionStatistics::updateStatistics(motionMap, sharedData.getFrameCounter());
    
    float variance = MotionStatistics::getVariance();
    float thresholdRaw = MotionStatistics::getThreshold();
    float alpha = MotionParameters::calculateAlpha(variance);
    float beta = MotionParameters::calculateBeta(variance);
    float gamma = MotionParameters::calculateGamma(variance);
    
    processAllPixels(
        motionMap.ptr<uchar>(), 
        motionMap.cols,
        sharedData.getWidth(), 
        sharedData.getHeight(),
        thresholdRaw, 
        alpha, 
        beta, 
        gamma
    );
}