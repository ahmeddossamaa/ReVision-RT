#pragma once
#include <opencv2/opencv.hpp>
#include "../core/data.hpp"

class Sobel {
public:
    // Calculate Sobel edges and store in importance_base
    static void calculate_sobel_energy(
        const cv::Mat& grayscale, 
        std::vector<std::vector<PixelCore>>& pixels
    );
};