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
    int seamId,
    SeamSelectionStrategy& strategy) {
    
    if (width <= 1 || height <= 1 || packedPixels.empty()) return;
    if (width <= targetWidth) return;
    
    calculateEnergy(packedPixels, width, height);
    
    // Pick starting column from bottom row (where cumulative costs are fully propagated)
    std::vector<std::pair<float, int>> bottomRow;
    bottomRow.reserve(width);

    for (int x = 0; x < width; ++x) {
        PixelCore* pixel = packedPixels[x][height - 1];
        if (!pixel) continue;
        bottomRow.push_back({pixel->energy, x});
    }

    if (bottomRow.empty()) return;

    int currentX = strategy.select(bottomRow);
    if (currentX < 0) return;

    // Trace seam upward (bottom → top), backtracking through the DP table
    PixelCore* prevPixel = nullptr;
    for (int y = height - 1; y >= 0; --y) {
        if (y < height - 1) {
            int bestX = currentX;
            float minEnergy = std::numeric_limits<float>::max();

            for (int dx = -1; dx <= 1; ++dx) {
                int checkX = currentX + dx;
                if (checkX >= 0 && checkX < width) {
                    PixelCore* checkPixel = packedPixels[checkX][y];
                    if (checkPixel && checkPixel->energy < minEnergy) {
                        minEnergy = checkPixel->energy;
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
        currentPixel->seamId = seamId;

        if (prevPixel) {
            // prevPixel is below currentPixel (higher y)
            currentPixel->linkSeamDown(prevPixel);
            prevPixel->linkSeamUp(currentPixel);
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
    
    float energy = pixel->importanceSnapshot;

    if (y > 0) {
        PixelCore* top      = packedPixels[x][y - 1];
        PixelCore* topLeft  = (x > 0)           ? packedPixels[x - 1][y - 1] : nullptr;
        PixelCore* topRight = (x < width - 1)   ? packedPixels[x + 1][y - 1] : nullptr;

        // Cumulative DP — always propagate minimum predecessor cost
        float predLeft  = topLeft  ? topLeft->energy  : std::numeric_limits<float>::max();
        float predMid   = top      ? top->energy      : std::numeric_limits<float>::max();
        float predRight = topRight ? topRight->energy : std::numeric_limits<float>::max();
        energy += std::min({predLeft, predMid, predRight});

        // Forward energy costs (Rubinstein) — interior pixels only
        if (x > 0 && x < width - 1) {
            PixelCore* left  = packedPixels[x - 1][y];
            PixelCore* right = packedPixels[x + 1][y];

            if (left && right && top && topLeft && topRight) {
                float commonCost  = std::abs(left->importanceSnapshot - right->importanceSnapshot);
                float path1Cost   = std::abs(left->importanceSnapshot  - top->importanceSnapshot);
                float path2Cost   = std::abs(topLeft->importanceSnapshot - topRight->importanceSnapshot);
                float path3Cost   = std::abs(right->importanceSnapshot - top->importanceSnapshot);
                energy += commonCost + std::min({path1Cost, path2Cost, path3Cost});
            }
        }
    }

    return energy;
}