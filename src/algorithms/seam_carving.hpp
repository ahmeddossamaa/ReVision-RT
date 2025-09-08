#include "../core/data.hpp"

class SeamCarving {
public:
    // Initial full energy calculation
    static void calculate_energy(
        std::vector<std::vector<PixelCore*>>& packed_pixels,
        int width, int height
    );
    
    // Incremental energy calculation using christmas tree approach
    static void calculate_energy_incremental(
        std::vector<std::vector<PixelCore*>>& packed_pixels,
        int width, int height
    );
    
    // Find seam and invalidate pixels + mark adjacent as dirty
    static void invalidate_seam(
        std::vector<std::vector<PixelCore*>>& packed_pixels,
        std::vector<std::vector<bool>>& pixel_validity,
        int width, int height
    );

private:
    static float calculate_forward_energy_for_pixel(
        const std::vector<std::vector<PixelCore*>>& packed_pixels,
        int x, int y, int width, int height
    );
};