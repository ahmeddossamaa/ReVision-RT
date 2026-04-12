// src/threads/motion.hpp
#pragma once
#include "../core/data.hpp"
#include "../utils/parameterManager.hpp"
#include "../utils/config.hpp"
#include "../utils/fpsTracker.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

class MotionThread : public BaseThread {
private:
    SharedData& sharedData;
    ParameterManager& params;
    FpsTracker fpsTracker;
    
    std::atomic<int> lastFrame{0};
    std::atomic<int> sobelCounter{0};
    
    // Previous motion for acceleration
    std::vector<std::vector<float>> prevMotion;

public:
    MotionThread(SharedData& data, ParameterManager& params);
    ~MotionThread();
    void start() override;

private:
    void runLoop();
    void initPrevMotion(int w, int h);
    void updateMotionMap();
    void updateSobel();
    void processMotion();
    
    float getMotionRaw(const uchar* ptr, int stride, int x, int y);
    float computeAcceleration(float currentMotion, float previousMotion);
    void updateAccumulator(PixelCore& pixel, float motion, float beta);
    void updateImportance(PixelCore& pixel, float motionNorm, float threshold);
    float computeScore(float acceleration, float importance);
    void checkAndQueueForValidation(PixelCore& pixel, float score, float threshold);
    
    void processPixel(PixelCore& pixel, float motionRaw, float prevMotionVal,
                      float beta, float threshold, float& outScore);
    void processAllPixels(const uchar* motionPtr, int stride, int w, int h, float beta);
};