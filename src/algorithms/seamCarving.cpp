#include "seamCarving.hpp"
#include "../utils/logger.hpp"

void SeamCarving::calculateEnergy(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    int width, int height) {
    
    if (packedPixels.empty() || width <= 0 || height <= 0) return;
    
    for (int y = 0; y <= height - 1; y++) {
        for (int x = 0; x < width; x++) {
            PixelCore* pixel = packedPixels[x][y];
            if (!pixel) continue;
            
            pixel->energy = y == 0
                ? pixel->importanceSnapshot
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
    int targetWidth,
    SeamSelectionStrategy& strategy) {
    
    if (width <= 1 || height <= 1 || packedPixels.empty()) return;
    if (width <= targetWidth) return;
    
    calculateEnergy(packedPixels, width, height);
    
    std::vector<std::pair<float, int>> bottomRow;
    bottomRow.reserve(width);

    for (int x = 0; x < width; ++x) {
        PixelCore* pixel = packedPixels[x][0];
        if (!pixel) continue;
        bottomRow.push_back({pixel->energy, x});
    }

    if (bottomRow.empty()) return;

    int currentX = strategy.select(bottomRow);
    if (currentX < 0) return;
    
    // Trace seam upward
    PixelCore* prevPixel = nullptr;
    for (int y = 0; y < height; ++y) {
        if (y > 0) {
            int bestX = currentX;
            float minEnergyRow = std::numeric_limits<float>::max();
            
            for (int dx = -1; dx <= 1; ++dx) {
                int checkX = currentX + dx;
                if (checkX >= 0 && checkX < width) {
                    PixelCore* checkPixel = packedPixels[checkX][y];
                    if (checkPixel && checkPixel->energy < minEnergyRow) {
                        minEnergyRow = checkPixel->energy;
                        bestX = checkX;
                    }
                }
            }
            currentX = bestX;
        }
        
        PixelCore* currentPixel = packedPixels[currentX][y];
        if (!currentPixel || !currentPixel->isValid()) continue;
        
        pixelValidity[currentPixel->originalX][currentPixel->originalY] = false;
        revalidatedMap.at<cv::Vec3b>(currentPixel->originalY, currentPixel->originalX) = cv::Vec3b(0, 0, 255);
        
        if (prevPixel) {
            prevPixel->linkSeamDown(currentPixel);
            currentPixel->linkSeamUp(prevPixel);
        } else {
            currentPixel->seamUp = nullptr;
        }
        
        prevPixel = currentPixel;
    }
    
    if (prevPixel) {
        prevPixel->seamDown = nullptr;
    }
}

float SeamCarving::calculateForwardEnergyForPixel(
    const std::vector<std::vector<PixelCore*>>& packedPixels,
    int x, int y, int width, int height) {
    
    if (x < 0 || y < 0 || x >= width || y >= height) return 0.0f;
    
    PixelCore* pixel = packedPixels[x][y];
    if (!pixel) return 0.0f;
    
    float energy = pixel->importanceSnapshot;
    
    if (y > 0 && x > 0 && x < width - 1) {
        PixelCore* left = packedPixels[x - 1][y];
        PixelCore* right = packedPixels[x + 1][y];
        PixelCore* top = packedPixels[x][y - 1];
        PixelCore* topLeft = packedPixels[x - 1][y - 1];
        PixelCore* topRight = packedPixels[x + 1][y - 1];
        
        if (left && right && top && topLeft && topRight) {
            float commonCost = std::abs(left->importanceSnapshot - right->importanceSnapshot);
            
            float path1Cost = std::abs(left->importanceSnapshot - top->importanceSnapshot);
            float path2Cost = std::abs(topLeft->importanceSnapshot - topRight->importanceSnapshot);
            float path3Cost = std::abs(right->importanceSnapshot - top->importanceSnapshot);
            
            float minPathCost = std::min({path1Cost, path2Cost, path3Cost});
            
            energy += commonCost + minPathCost;
        }
    }
    
    return energy;
}