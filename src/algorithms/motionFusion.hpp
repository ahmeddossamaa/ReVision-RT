// src/algorithms/motionFusion.hpp
#pragma once
#include "../core/pixelCore.hpp"
#include "../utils/logger.hpp"
#include <opencv2/opencv.hpp>
#include <vector>

class MotionFusion {
public:
    static void updatePixelMotion(
        std::vector<std::vector<PixelCore>>& pixels,
        const cv::Mat& motionMap,
        float alpha,
        float beta,
        float gamma,
        float threshold
    );
    
    static float calculateScale(const std::vector<std::vector<PixelCore>>& pixels);
};