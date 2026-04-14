// src/utils/fpsTracker.hpp
#pragma once
#include <atomic>
#include <chrono>

// Tracks FPS using exponential moving average on frame intervals
class FpsTracker {
private:
    std::atomic<float> fps{30.0f};
    std::atomic<float> interval{0.033f};
    std::chrono::steady_clock::time_point lastTick;
    float alpha = 0.9f;
    bool initialized = false;

public:
    FpsTracker(float initialFps = 30.0f, float smoothing = 0.9f);
    void tick();
    float getFps() const;
    float getInterval() const;
};