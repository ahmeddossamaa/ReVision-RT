// src/core/parameterManager.cpp
#include "parameterManager.hpp"
#include <algorithm>

// Recomputes beta from fps ratio and half-life multiplier
void ParameterManager::recomputeBeta() {
    float mFps = motionFps.load();
    float rFps = retargetFps.load();
    
    if (rFps < 0.001f) rFps = 0.001f;
    
    float tau = mFps / rFps;
    float k = halfLifeMultiplier.load();
    
    float newBeta = std::pow(0.5f, 1.0f / (k * tau));
    newBeta = std::clamp(newBeta, 0.5f, 0.995f);
    
    beta.store(newBeta);
}

void ParameterManager::reportMotionFps(float fps) {
    motionFps.store(fps);
    recomputeBeta();
}

void ParameterManager::reportRetargetFps(float fps) {
    retargetFps.store(fps);
    recomputeBeta();
}

float ParameterManager::getBeta() const {
    return beta.load();
}

float ParameterManager::getFpsRatio() const {
    float rFps = retargetFps.load();
    if (rFps < 0.001f) rFps = 0.001f;
    return motionFps.load() / rFps;
}

float ParameterManager::getEmaSmoothingAlpha() const {
    return emaSmoothingAlpha.load();
}

float ParameterManager::getTriggerSensitivity() const {
    return triggerSensitivity.load();
}

float ParameterManager::getHalfLifeMultiplier() const {
    return halfLifeMultiplier.load();
}

void ParameterManager::setHalfLifeMultiplier(float k) {
    halfLifeMultiplier.store(std::clamp(k, 0.5f, 10.0f));
    recomputeBeta();
}

void ParameterManager::setEmaSmoothingAlpha(float alpha) {
    emaSmoothingAlpha.store(std::clamp(alpha, 0.5f, 0.99f));
}

void ParameterManager::setTriggerSensitivity(float c) {
    triggerSensitivity.store(std::clamp(c, 0.1f, 5.0f));
}