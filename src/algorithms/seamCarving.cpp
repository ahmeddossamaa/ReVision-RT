#include "seamCarving.hpp"
#include "../utils/logger.hpp"

void SeamCarving::calculateEnergyIncremental(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    int width, int height) {
    
    if (packedPixels.empty() || width <= 0 || height <= 0) return;
    
    Logger::debug("Running incremental energy calculation (christmas tree)", "SeamCarving");
    
    // Process dirty pixels row by row (top to bottom)
    for (int y = 0; y < height; ++y) {
        bool anyDirtyInRow = false;
        
        for (int x = 0; x < width; ++x) {
            PixelCore* pixel = packedPixels[x][y];
            // Logger::info("checking energy" + std::to_string(pixel->energy) + " - " + std::to_string(pixel->energyDirty), "SeamCarving");
            // std::this_thread::sleep_for(std::chrono::milliseconds(100));
            // if (!pixel || !pixel->energyDirty) continue;
            
            anyDirtyInRow = true;
            float oldEnergy = pixel->energy;
            
            // Recalculate forward energy for this pixel
            float newEnergy = calculateForwardEnergyForPixel(packedPixels, x, y, width, height);
            pixel->energy = newEnergy;
            pixel->energyDirty = false;
            
            // If energy changed significantly, mark 3 pixels below as dirty
            // const float energyThreshold = 0.001f;
            // if (std::abs(newEnergy - oldEnergy) > energyThreshold && y < height - 1) {
            //     for (int dx = -1; dx <= 1; ++dx) {
            //         int childX = x + dx;
            //         if (childX >= 0 && childX < width && packedPixels[childX][y + 1]) {
            //             packedPixels[childX][y + 1]->energyDirty = true;
            //         }
            //     }
            // }
        }
        
        // Early termination: if no dirty pixels in this row, we're done
        if (!anyDirtyInRow) {
            break;
        }
    }
}

float SeamCarving::calculateForwardEnergyForPixel(
    const std::vector<std::vector<PixelCore*>>& packedPixels,
    int x, int y, int width, int height) {
    
    if (x < 0 || y < 0 || x >= width || y >= height) return 0.0f;
    
    PixelCore* pixel = packedPixels[x][y];
    if (!pixel) return 0.0f;
    
    float energy = pixel->importanceCurrent;
    
    if (y > 0) {
        // Forward energy: cost of removing this pixel
        float removalCost = 0.0f;
        
        // Cost of connecting left and right neighbors
        if (x > 0 && x < width - 1) {
            PixelCore* leftPixel = packedPixels[x - 1][y];
            PixelCore* rightPixel = packedPixels[x + 1][y];
            if (leftPixel && rightPixel) {
                float left = leftPixel->importanceCurrent;
                float right = rightPixel->importanceCurrent;
                removalCost += std::abs(right - left);
            }
        }
        
        // Cost of connecting to neighbors above
        if (x > 0) {
            PixelCore* aboveLeft = packedPixels[x - 1][y - 1];
            PixelCore* currentLeft = packedPixels[x - 1][y];
            if (aboveLeft && currentLeft) {
                removalCost += std::abs(aboveLeft->importanceCurrent - currentLeft->importanceCurrent);
            }
        }
        
        if (x < width - 1) {
            PixelCore* aboveRight = packedPixels[x + 1][y - 1];
            PixelCore* currentRight = packedPixels[x + 1][y];
            if (aboveRight && currentRight) {
                removalCost += std::abs(aboveRight->importanceCurrent - currentRight->importanceCurrent);
            }
        }
        
        energy += removalCost * 0.5f;
    }
    
    return energy;
}

void SeamCarving::invalidateSeam(
    std::vector<std::vector<PixelCore*>>& packedPixels,
    std::vector<std::vector<bool>>& pixelValidity,
    int width, int height) {
    
    if (width <= 1 || height <= 1 || packedPixels.empty()) return;
    
    // Find minimum energy seam
    std::vector<int> seam(height);
    
    // Start from bottom row - find minimum energy pixel
    int currentX = 0;
    float minEnergy = std::numeric_limits<float>::max();
    for (int x = 0; x < width; ++x) {
        PixelCore* pixel = packedPixels[x][height-1];
        if (pixel && pixel->energy < minEnergy) {
            minEnergy = pixel->energy;
            currentX = x;
        }
    }
    seam[height-1] = currentX;
    
    // Build seam path upward with pointer chaining
    PixelCore* currentPixel = packedPixels[currentX][height-1];
    if (currentPixel) {
        currentPixel->seamDown = nullptr;
    }
    
    for (int y = height - 2; y >= 0; --y) {
        int bestX = currentX;
        float minEnergyRow = std::numeric_limits<float>::max();
        
        // Check neighbors (left, center, right)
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
        
        // Move to next pixel and build chain
        PixelCore* previousPixel = currentPixel;
        currentX = bestX;
        currentPixel = packedPixels[currentX][y];
        seam[y] = currentX;
        
        // Link seam pointers
        if (currentPixel && previousPixel) {
            currentPixel->linkSeamDown(previousPixel);
            previousPixel->linkSeamUp(currentPixel);
            
            // Invalidate pixel using stored coordinates
            if (currentPixel->isValid()) {
                pixelValidity[currentPixel->originalX][currentPixel->originalY] = false;
            }
        }
    }
    
    // Finish seam chain at top
    if (currentPixel) {
        currentPixel->seamUp = nullptr;
    }
    
    // CHRISTMAS TREE INITIALIZATION: Mark adjacent pixels at top as dirty
    int topSeamX = seam[0];
    for (int dx = -1; dx <= 1; dx += 2) {  // Only left (-1) and right (+1), not center
        int adjX = topSeamX + dx;
        if (adjX >= 0 && adjX < width) {
            PixelCore* adjPixel = packedPixels[adjX][0];
            if (adjPixel) {
                adjPixel->energyDirty = true;
            }
        }
    }
    
    Logger::debug("Seam removed, marked adjacent pixels as dirty for next iteration", "SeamCarving");
}