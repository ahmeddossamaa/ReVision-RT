// src/algorithms/motionParameters.hpp
#pragma once

class MotionParameters {
public:
    static float calculateAlpha(float variance);
    static float calculateBeta(float alpha);
    static float calculateGamma(float variance);
};