// src/algorithms/motionParameters.cpp
#include "motionParameters.hpp"
#include <algorithm>
#include <cmath>

float MotionParameters::calculateAlpha(float variance) {
    constexpr float ALPHA_MIN = 0.70f;
    constexpr float ALPHA_MAX = 0.95f;
    constexpr float VARIANCE_MAX = 100.0f;
    
    float normalizedVariance = std::min(1.0f, variance / VARIANCE_MAX);
    return ALPHA_MIN + (ALPHA_MAX - ALPHA_MIN) * normalizedVariance;
}

float MotionParameters::calculateBeta(float alpha) {
    constexpr float BETA_MIN = 0.92f;
    constexpr float BETA_MAX = 0.98f;
    
    // Map alpha [0.70, 0.95] to beta [0.92, 0.98]
    float normalizedAlpha = (alpha - 0.70f) / 0.25f;
    return BETA_MIN + (BETA_MAX - BETA_MIN) * normalizedAlpha;
}

float MotionParameters::calculateGamma(float variance) {
    constexpr float GAMMA_MIN = 0.15f;  // Minimum residue accumulation
    constexpr float GAMMA_MAX = 0.30f;  // Maximum residue accumulation
    constexpr float VARIANCE_MAX = 100.0f;
    
    float normalizedVariance = std::min(1.0f, variance / VARIANCE_MAX);
    return GAMMA_MIN + (GAMMA_MAX - GAMMA_MIN) * normalizedVariance;
}