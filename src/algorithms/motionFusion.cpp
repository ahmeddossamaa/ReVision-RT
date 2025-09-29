// src/algorithms/motionFusion.cpp
#include "motionFusion.hpp"

void MotionFusion::updatePixelMotion(
    std::vector<std::vector<PixelCore>>& pixels,
    const cv::Mat& motionMap,
    float alpha,
    float beta,
    float gamma,
    float threshold) {
    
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

            // In MotionFusion::updatePixelMotion, after the main loop
static int logCounter = 0;
if (++logCounter % 100 == 0) {
    // Log a sample pixel in middle of frame
    int midX = w / 2;
    int midY = h / 2;
    PixelCore& pixel = pixels[midX][midY];
    
    Logger::info("Pixel[" + std::to_string(midX) + "," + std::to_string(midY) + 
                 "] base=" + std::to_string(pixel.importanceBase) +
                 ", current=" + std::to_string(pixel.currentMotion) +
                 ", residue=" + std::to_string(pixel.motionResidue) +
                 ", final=" + std::to_string(pixel.importanceCurrent), "PixelDebug");
}
}

float MotionFusion::calculateScale(const std::vector<std::vector<PixelCore>>& pixels) {
    if (pixels.empty()) return 1.0f;
    
    float sum = 0.0f;
    int count = 0;
    
    for (const auto& col : pixels) {
        for (const auto& pixel : col) {
            sum += pixel.importanceBase;
            count++;
        }
    }
    
    float avgImportance = count > 0 ? sum / count : 1.0f;  // Minimum 1.0 to avoid division issues
    return std::max(1.0f, avgImportance) / 10.0f;
}