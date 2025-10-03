// src/algorithms/sobel.cpp
#include "sobel.hpp"
#include "../utils/logger.hpp"

void Sobel::calculateSobelEnergy(
    const cv::Mat& grayscale,
    std::vector<std::vector<PixelCore>>& pixels) {
    
    if (grayscale.empty() || pixels.empty()) {
        Logger::warn("Empty input data", "Sobel");
        return;
    }
    
    cv::Mat gradX, gradY, absGradX, absGradY, sobelCombined;
    
    // Calculate Sobel gradients
    cv::Sobel(grayscale, gradX, CV_16S, 1, 0, 3);
    cv::Sobel(grayscale, gradY, CV_16S, 0, 1, 3);
    
    // Convert to absolute values
    cv::convertScaleAbs(gradX, absGradX);
    cv::convertScaleAbs(gradY, absGradY);
    
    // Combine gradients
    cv::addWeighted(absGradX, 0.5, absGradY, 0.5, 0, sobelCombined);
    
    // Store in pixels array - normalized to 0-1
    int maxX = std::min(grayscale.cols, static_cast<int>(pixels.size()));
    int maxY = std::min(grayscale.rows, static_cast<int>(pixels[0].size()));
    
    for (int x = 0; x < maxX; ++x) {
        for (int y = 0; y < maxY; ++y) {
            float sobelValue = sobelCombined.at<uchar>(y, x) / 255.0f;
            pixels[x][y].energy = sobelValue;
            pixels[x][y].importanceBase = sobelValue;
            // Don't overwrite importanceCurrent - motion thread will update it
        }
    }
    
    Logger::debug("Calculated Sobel energy for " + std::to_string(maxX) + "x" + std::to_string(maxY) + " pixels", "Sobel");
}