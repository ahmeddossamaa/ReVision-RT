// src/utils/fpsTracker.cpp
#include "fpsTracker.hpp"

FpsTracker::FpsTracker(float initialFps, float smoothing) 
    : alpha(smoothing) {
    fps.store(initialFps);
    interval.store(1.0f / initialFps);
}

// Call at end of each frame
void FpsTracker::tick() {
    auto now = std::chrono::steady_clock::now();
    
    if (!initialized) {
        lastTick = now;
        initialized = true;
        return;
    }
    
    float delta = std::chrono::duration<float>(now - lastTick).count();
    lastTick = now;
    
    if (delta > 0.0f && delta < 1.0f) {
        float currentInterval = interval.load();
        float newInterval = alpha * currentInterval + (1.0f - alpha) * delta;
        interval.store(newInterval);
        fps.store(1.0f / newInterval);
    }
}

float FpsTracker::getFps() const {
    return fps.load();
}

float FpsTracker::getInterval() const {
    return interval.load();
}