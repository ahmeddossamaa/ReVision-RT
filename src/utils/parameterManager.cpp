// src/core/parameterManager.cpp
#include "parameterManager.hpp"
#include <algorithm>

// Recomputes beta from fps ratio and half-life multiplier
void ParameterManager::recomputeBeta() {
    float mFps = motionFps.load();
    if (mFps < 0.001f) mFps = 0.001f;

    float halfLifeTicks = halfLifeMultiplier.load() * mFps;
    beta.store(std::clamp(std::pow(0.5f, 1.0f / halfLifeTicks), 0.5f, 0.995f));
}

void ParameterManager::reportMotionFps(float fps) {
    motionFps.store(fps);
    recomputeBeta();
}

void ParameterManager::reportRetargetFps(float fps) {
    retargetFps.store(fps);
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
    halfLifeMultiplier.store(std::clamp(k, 0.5f, 100.0f));
    recomputeBeta();
}

void ParameterManager::setEmaSmoothingAlpha(float alpha) {
    emaSmoothingAlpha.store(std::clamp(alpha, 0.5f, 0.99f));
}

void ParameterManager::setTriggerSensitivity(float c) {
    triggerSensitivity.store(std::clamp(c, 0.1f, 5.0f));
}