// src/core/parameterManager.hpp
#pragma once
#include <atomic>
#include <cmath>

// Central parameter store for motion and revalidation
class ParameterManager {
private:
    // Reported fps values
    std::atomic<float> motionFps{30.0f};
    std::atomic<float> retargetFps{10.0f};
    
    // Tunables
    std::atomic<float> halfLifeMultiplier{4.0f};  // k: seconds of motion time for 50% importanceCurrent decay
    std::atomic<float> emaSmoothingAlpha{0.85f};  // α_ema: threshold smoothing
    std::atomic<float> triggerSensitivity{1.0f};  // c: std multiplier for trigger

    // Computed
    std::atomic<float> beta{0.9f};

    void recomputeBeta();

public:
    // Fps reporting
    void reportMotionFps(float fps);
    void reportRetargetFps(float fps);
    
    // Getters for computed params
    float getBeta() const;
    float getFpsRatio() const;
    
    // Getters for tunables
    float getEmaSmoothingAlpha() const;
    float getTriggerSensitivity() const;
    float getHalfLifeMultiplier() const;

    // Setters for runtime tuning
    void setHalfLifeMultiplier(float k);
    void setEmaSmoothingAlpha(float alpha);
    void setTriggerSensitivity(float c);
};