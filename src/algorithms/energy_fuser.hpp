#pragma once
#include "../core/data.hpp"

class EnergyFuser {
public:
    // Fuse importance_base + motion data into importance_current
    static void fuse_energy(
        std::vector<std::vector<PixelCore>>& pixels,
        int width, int height,
        float sobel_weight = 0.7f,
        float motion_weight = 0.3f
    );
};