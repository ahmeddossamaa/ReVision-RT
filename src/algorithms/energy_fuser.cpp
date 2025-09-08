#include "energy_fuser.hpp"

void EnergyFuser::fuse_energy(
    std::vector<std::vector<PixelCore>>& pixels,
    int width, int height,
    float sobel_weight,
    float motion_weight
) {
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            PixelCore& pixel = pixels[x][y];
            
            // For first frame, no motion data yet - just use sobel
            float motion_energy = 0.0f;  // TODO: Will be calculated by motion thread later
            
            // Fuse energies
            pixel.importance_current = (sobel_weight * pixel.importance_base) + (motion_weight * motion_energy);
        }
    }
}