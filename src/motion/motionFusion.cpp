// src/algorithms/motionFusion.cpp
#include "motionFusion.hpp"

void MotionFusion::updatePixelMotion(
    std::vector<std::vector<PixelCore>>& pixels,
    const cv::Mat& motionMap,
    float alpha,
    float beta,
    float gamma,
    float threshold) {
    
    // DEPRECATED - logic moved to MotionThread::processMotion() for optimization
    // Kept for compatibility if called elsewhere
    if (motionMap.empty() || pixels.empty()) return;
    
    float scale = calculateScale(pixels);
    int w = static_cast<int>(pixels.size());
    int h = static_cast<int>(pixels[0].size());
    
    const uchar* motionPtr = motionMap.ptr<uchar>();
    int stride = motionMap.cols;
    
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            PixelCore& pixel = pixels[x][y];
            float motionValue = motionPtr[y * stride + x];
            
            float hasMotion = (motionValue > threshold) ? 1.0f : 0.0f;
            float scaledMotion = motionValue * scale * hasMotion;
            
            pixel.currentMotion = pixel.currentMotion * alpha + scaledMotion;
            pixel.motionResidue = pixel.motionResidue * beta + scaledMotion * gamma;
            pixel.importanceCurrent = pixel.importanceBase + pixel.currentMotion + pixel.motionResidue;
        }
    }
}

float MotionFusion::calculateScale(const std::vector<std::vector<PixelCore>>& pixels) {
    return 1.0f;
}