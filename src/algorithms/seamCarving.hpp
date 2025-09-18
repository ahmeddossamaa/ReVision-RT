#pragma once
#include "../core/data.hpp"

class SeamCarving {
public:
    // Initial full energy calculation
    static void calculateEnergy(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );
    
    // Incremental energy calculation using christmas tree approach
    static void calculateEnergyIncremental(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );
    
    // Find seam and invalidate pixels + mark adjacent as dirty
    static void invalidateSeam(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        std::vector<std::vector<bool>>& pixelValidity,
        int width, int height
    );

private:
    static float calculateForwardEnergyForPixel(
        const std::vector<std::vector<PixelCore*>>& packedPixels,
        int x, int y, int width, int height
    );
};