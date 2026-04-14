// src/algorithms/motionParameters.cpp
#include "motionParameters.hpp"
#include <algorithm>
#include <cmath>

float MotionParameters::calculateAlpha(float variance) {
    constexpr float ALPHA_MIN = 0.70f;
    constexpr float ALPHA_MAX = 0.95f;
    constexpr float VARIANCE_MAX = 0.1f;
    
    float normalizedVariance = std::min(1.0f, variance / VARIANCE_MAX);
    return ALPHA_MIN + (ALPHA_MAX - ALPHA_MIN) * normalizedVariance;
}

float MotionParameters::calculateBeta(float variance) {
    constexpr float BETA_MIN = 0.92f;   // fast decay (slow motion)
    constexpr float BETA_MAX = 0.985f;  // slow decay (fast motion, trail persists)
    constexpr float VARIANCE_MAX = 0.1f;
    
    float normalizedVariance = std::min(1.0f, variance / VARIANCE_MAX);
    // INVERTED: high variance → high beta → slow decay → trail persists
    return BETA_MIN + (BETA_MAX - BETA_MIN) * normalizedVariance;
}

float MotionParameters::calculateGamma(float variance) {
    constexpr float GAMMA_MIN = 0.15f;
    constexpr float GAMMA_MAX = 0.30f;
    constexpr float VARIANCE_MAX = 0.1f;
    
    float normalizedVariance = std::min(1.0f, variance / VARIANCE_MAX);
    return GAMMA_MIN + (GAMMA_MAX - GAMMA_MIN) * normalizedVariance;
}