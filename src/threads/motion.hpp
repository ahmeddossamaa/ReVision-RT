// src/threads/motion.hpp
#pragma once
#include "../core/data.hpp"
#include "../utils/config.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

class MotionThread : public BaseThread {
private:
    SharedData& sharedData;
    std::atomic<int> lastFrame{0};
    std::atomic<int> sobelCounter{0};
public:
    MotionThread(SharedData& data);
    ~MotionThread();

    void start() override;
private:
    void runLoop();
    bool hasNewFrame() const;
    void refreshSobel();
    void updateMotionMap();
    void processMotion();

    float getMotionValueRaw(const uchar* motionPtr, int stride, int x, int y);
    float normalizeMotion(float rawValue);
    float decayAndAccumulate(float current, float newValue, float decayFactor, float cap);
    void updateCurrentMotion(PixelCore& pixel, float scaledMotion, float alpha);
    void updateMotionResidue(PixelCore& pixel, float scaledMotion, float beta, float gamma);
    void updateImportance(PixelCore& pixel);
    void checkAndQueueForValidation(PixelCore& pixel, float motionRaw, float thresholdRaw);
    void processPixel(PixelCore& pixel, float motionRaw, float thresholdRaw, float alpha, float beta, float gamma);
    void processAllPixels(const uchar* motionPtr, int stride, int w, int h, float thresholdRaw, float alpha, float beta, float gamma);
};