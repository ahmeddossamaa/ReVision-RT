#include "sobel.hpp"
#include <opencv2/opencv.hpp>

void Sobel::calculate_sobel_energy(
    const cv::Mat& grayscale, 
    std::vector<std::vector<PixelCore>>& pixels) {
    
    if (grayscale.empty()) return;
    
    cv::Mat grad_x, grad_y, abs_grad_x, abs_grad_y, sobel_combined;
    
    // Calculate Sobel gradients
    cv::Sobel(grayscale, grad_x, CV_16S, 1, 0, 3);
    cv::Sobel(grayscale, grad_y, CV_16S, 0, 1, 3);
    
    // Convert to absolute values
    cv::convertScaleAbs(grad_x, abs_grad_x);
    cv::convertScaleAbs(grad_y, abs_grad_y);
    
    // Combine gradients
    cv::addWeighted(abs_grad_x, 0.5, abs_grad_y, 0.5, 0, sobel_combined);
    
    // Store in pixels array
    for (int x = 0; x < grayscale.cols && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < grayscale.rows && y < static_cast<int>(pixels[x].size()); ++y) {
            float sobel_value = sobel_combined.at<uchar>(y, x) / 255.0f;  // Normalize to 0-1
            pixels[x][y].importance_base = sobel_value;
        }
    }
}