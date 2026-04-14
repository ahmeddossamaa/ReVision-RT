#pragma once
#include "../core/data.hpp"
#include "strategies/seam.selection.strategy.hpp"
#include "strategies/basic.seam.selection.strategy.hpp"
#include "strategies/random.seam.selection.strategy.hpp"
#include <vector>

class SeamCarving {
public:
    static void calculateEnergy(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );

    static void calculateEnergyIncremental(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        int width, int height
    );

    static void invalidateSeam(
        std::vector<std::vector<PixelCore*>>& packedPixels,
        std::vector<std::vector<bool>>& pixelValidity,
        cv::Mat& revalidatedMap,
        std::vector<float>& spatialDensity,
        std::vector<float>& spatialPenalty,
        int width, int height,
        int targetWidth,
        int seamId,
        SeamSelectionStrategy& strategy = defaultStrategy()
    );

private:
    static float calculateForwardEnergyForPixel(
        const std::vector<std::vector<PixelCore*>>& packedPixels,
        int x, int y, int width, int height
    );
    
    static SeamSelectionStrategy& defaultStrategy() {
        static BasicSeamSelectionStrategy instance;
        return instance;
    }
};