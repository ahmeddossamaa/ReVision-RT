#include "energyFuser.hpp"
#include "../utils/logger.hpp"

void EnergyFuser::fuseEnergy(
    std::vector<std::vector<PixelCore>>& pixels,
    int width, int height,
    float sobelWeight,
    float motionWeight
) {
    Logger::info("EnergyFuser called for " + std::to_string(width) + "x" + std::to_string(height), "EnergyFuser");
    if (pixels.empty() || width <= 0 || height <= 0) {
        Logger::warn("Invalid input parameters", "EnergyFuser");
        return;
    }
    
    if (sobelWeight < 0.0f || motionWeight < 0.0f) {
        Logger::warn("Negative weights provided, using absolute values", "EnergyFuser");
        sobelWeight = std::abs(sobelWeight);
        motionWeight = std::abs(motionWeight);
    }
    
    int processedPixels = 0;
    for (int x = 0; x < width && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < height && y < static_cast<int>(pixels[x].size()); ++y) {
            PixelCore& pixel = pixels[x][y];
            
            // For first frame, no motion data yet - just use sobel
            float motionEnergy = 0.0f;  // TODO: Will be calculated by motion thread later
            
            // Fuse energies
            pixel.importanceCurrent = (sobelWeight * pixel.importanceBase) + (motionWeight * motionEnergy);
            processedPixels++;
        }
    }
    
    Logger::debug("Fused energy for " + std::to_string(processedPixels) + " pixels", "EnergyFuser");
}