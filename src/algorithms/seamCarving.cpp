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
    std::vector<float>& spatialPenalty,  // External penalty vector
    int width, int height,
    int targetWidth) {
    
    if (width <= 1 || height <= 1 || packedPixels.empty()) return;
    if (width <= targetWidth) return;
    
    calculateEnergy(packedPixels, width, height);
    
    int seamsToRemove = width - targetWidth;
    float ratio = static_cast<float>(seamsToRemove) / width;
    
    // Collect bottom row with combined scoring
    std::vector<std::pair<float, int>> bottomRow;
    bottomRow.reserve(width);
    
    constexpr float LAMBDA = 0.5f;  // Density penalty weight
    
    for (int x = 0; x < width; ++x) {
        PixelCore* pixel = packedPixels[x][0];
        if (!pixel) continue;
        
        int origX = pixel->originalX;
        if (origX < 0 || origX >= spatialPenalty.size()) continue;
        
        float densityPenalty = (origX < seamDensity.size()) 
            ? LAMBDA * seamDensity[origX] 
            : 0.0f;
        
        // Apply both energy, density, and external spatial penalty
        float score = pixel->energy + densityPenalty + spatialPenalty[origX];
        bottomRow.push_back({score, x});
    }
    
    if (bottomRow.empty()) return;
    
    // Find threshold for bottom ratio%
    int candidateCount = static_cast<int>(bottomRow.size() * ratio);
    if (candidateCount < 1) candidateCount = 1;
    
    std::nth_element(bottomRow.begin(),
                     bottomRow.begin() + candidateCount,
                     bottomRow.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });
    
    float threshold = bottomRow[candidateCount - 1].first;
    
    // Collect candidates below threshold
    std::vector<int> candidates;
    candidates.reserve(candidateCount);
    for (const auto& [score, x] : bottomRow) {
        if (score <= threshold) {
            candidates.push_back(x);
        }
    }
    
    if (candidates.empty()) {
        candidates.push_back(bottomRow[0].second);
    }
    
    // Random selection from candidates
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> distr(0, candidates.size() - 1);
    int currentX = candidates[distr(gen)];
    
    // Update density for selected column
    PixelCore* startPixel = packedPixels[currentX][0];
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