#include "seamCarving.hpp"
#include "../utils/logger.hpp"
#include <random>

void SeamCarving::calculateEnergy(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    int width, int height) {
    
    if (packedPixels.empty() || width <= 0 || height <= 0) return;
    
    for (int y = 0; y <= height - 1; y++) {
        for (int x = 0; x < width; x++) {
            PixelCore* pixel = packedPixels[x][y];
            if (!pixel) continue;
            
            pixel->energy = y == 0
                ? pixel->importanceCurrent
                : calculateForwardEnergyForPixel(packedPixels, x, y, width, height);
        }
    }
}

void SeamCarving::calculateEnergyIncremental(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    int width, int height) {
    
    calculateEnergy(packedPixels, width, height);
}

void SeamCarving::invalidateSeam(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    std::vector<std::vector<bool>>& pixelValidity,
    cv::Mat& revalidatedMap,
    std::vector<float>& seamDensity,
    std::vector<float>& spatialPenalty,
    int width, int height,
    int targetWidth
) {
    
    if (width <= 1 || height <= 1 || packedPixels.empty()) return;
    if (width <= targetWidth) return;
    
    calculateEnergy(packedPixels, width, height);
    
    constexpr float LAMBDA = 0.5f;
    static int lastCarvedX = -1;  // ADD THIS
    
    // Find minimum score in bottom row
    int bestX = -1;
    float minScore = std::numeric_limits<float>::max();
    
    for (int x = 0; x < width; ++x) {
        PixelCore* pixel = packedPixels[x][height - 1];
        if (!pixel) continue;
        
        int origX = pixel->originalX;
        if (origX < 0 || origX >= spatialPenalty.size()) continue;
        
        float densityPenalty = (origX < seamDensity.size()) 
            ? LAMBDA * seamDensity[origX] 
            : 0.0f;
        
        // ADD PROXIMITY PENALTY
        float proximityPenalty = 0.0f;
        if (lastCarvedX >= 0) {
            proximityPenalty = exp(-abs(origX - lastCarvedX) / 20.0f) * 2.0f;
        }
        
        float score = pixel->energy + densityPenalty + spatialPenalty[origX] + proximityPenalty;
        
        if (score < minScore) {
            minScore = score;
            bestX = x;
        }
    }
    
    if (bestX < 0) return;
    
    // Update last carved position
    PixelCore* selectedPixel = packedPixels[bestX][height - 1];
    if (selectedPixel) {
        lastCarvedX = selectedPixel->originalX;  // ADD THIS
    }
    
    // Update density for selected column
    PixelCore* startPixel = packedPixels[bestX][height - 1];
    if (startPixel && startPixel->originalX >= 0 && startPixel->originalX < seamDensity.size()) {
        constexpr int WINDOW = 7;
        int origX = startPixel->originalX;
        for (int dx = -WINDOW; dx <= WINDOW; ++dx) {
            int x = origX + dx;
            if (x >= 0 && x < seamDensity.size()) {
                seamDensity[x] += 1.0f;
            }
        }
    }
    
    // Trace seam upward (decreasing y)
    int currentX = bestX;
    PixelCore* prevPixel = nullptr;
    
    for (int y = height - 1; y >= 0; --y) {
        if (y < height - 1) {
            int bestDir = currentX;
            float minEnergyRow = std::numeric_limits<float>::max();
            
            for (int dx = -1; dx <= 1; ++dx) {
                int checkX = currentX + dx;
                if (checkX >= 0 && checkX < width) {
                    PixelCore* checkPixel = packedPixels[checkX][y];
                    if (checkPixel && checkPixel->energy < minEnergyRow) {
                        minEnergyRow = checkPixel->energy;
                        bestDir = checkX;
                    }
                }
            }
            currentX = bestDir;
        }
        
        PixelCore* currentPixel = packedPixels[currentX][y];
        if (!currentPixel || !currentPixel->isValid()) continue;
        
        pixelValidity[currentPixel->originalX][currentPixel->originalY] = false;
        revalidatedMap.at<cv::Vec3b>(currentPixel->originalY, currentPixel->originalX) = cv::Vec3b(0, 0, 255);
        
        if (prevPixel) {
            prevPixel->linkSeamUp(currentPixel);      // Reversed
            currentPixel->linkSeamDown(prevPixel);    // Reversed
        } else {
            currentPixel->seamDown = nullptr;
        }
        
        prevPixel = currentPixel;
    }
    
    if (prevPixel) {
        prevPixel->seamUp = nullptr;
    }
}

float SeamCarving::calculateForwardEnergyForPixel(
    const std::vector<std::vector<PixelCore*>>& packedPixels,
    int x, int y, int width, int height) {
    
    if (x < 0 || y < 0 || x >= width || y >= height) return 0.0f;
    
    PixelCore* pixel = packedPixels[x][y];
    if (!pixel) return 0.0f;
    
    float energy = pixel->importanceCurrent;
    
    if (y > 0 && x > 0 && x < width - 1) {
        PixelCore* left = packedPixels[x - 1][y];
        PixelCore* right = packedPixels[x + 1][y];
        PixelCore* top = packedPixels[x][y - 1];
        PixelCore* topLeft = packedPixels[x - 1][y - 1];
        PixelCore* topRight = packedPixels[x + 1][y - 1];
        
        if (left && right && top && topLeft && topRight) {
            float commonCost = std::abs(left->importanceCurrent - right->importanceCurrent);
            
            float path1Cost = std::abs(left->importanceCurrent - top->importanceCurrent);
            float path2Cost = std::abs(topLeft->importanceCurrent - topRight->importanceCurrent);
            float path3Cost = std::abs(right->importanceCurrent - top->importanceCurrent);
            
            float minPathCost = std::min({path1Cost, path2Cost, path3Cost});
            
            energy += commonCost + minPathCost;
        }
    }
    
    return energy;
}