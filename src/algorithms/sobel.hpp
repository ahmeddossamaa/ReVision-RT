#pragma once
#include <opencv2/opencv.hpp>
#include "../core/data.hpp"

class Sobel {
public:
    // Calculate Sobel edges and store in importanceBase
    static void calculateSobelEnergy(
        const cv::Mat& grayscale, 
        std::vector<std::vector<PixelCore>>& pixels
    );
};