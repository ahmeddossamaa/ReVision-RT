#pragma once
#include "../core/data.hpp"
#include <vector>

class SeamCarving {
public:
    // Calculate DP energy (bottom-up) for all pixels
    static void calculateEnergy(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );
    
    // Incremental energy calculation (christmas tree optimization - TODO)
    static void calculateEnergyIncremental(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );
    
    // Combined: calculate energy + find seam + remove it
    static void invalidateSeam(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        std::vector<std::vector<bool>>& pixelValidity,
        cv::Mat& revalidatedMap,
        std::vector<float>& spatialDensity,
        std::vector<float>& spatialPenalty,
        int width, int height,
        int targetWidth
    );

private:
    // Calculate forward energy for a single pixel
    static float calculateForwardEnergyForPixel(
        const std::vector<std::vector<PixelCore*>>& packedPixels,
        int x, int y, int width, int height
    );
};