#pragma once
#include "../core/data.hpp"

class EnergyFuser {
public:
    // Fuse importanceBase + motion data into importanceCurrent
    static void fuseEnergy(
        std::vector<std::vector<PixelCore>>& pixels,
        int width, int height,
        float sobelWeight = 1.0f,
        float motionWeight = 0.0f
    );
};