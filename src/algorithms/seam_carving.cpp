#include "seam_carving.hpp"
#include "../core/data.hpp"

void SeamCarving::calculate_energy_incremental(
    std::vector<std::vector<PixelCore*>>& packed_pixels,
    int width, int height) {
    
    // std::cout << "[SeamCarving] Running incremental energy calculation (christmas tree)" << std::endl;
    
    // Process dirty pixels row by row (top to bottom)
    for (int y = 0; y < height; ++y) {
        bool any_dirty_in_row = false;
        
        for (int x = 0; x < width; ++x) {
            PixelCore* pixel = packed_pixels[x][y];
            
            if (!pixel->energyDirty) continue;
            
            any_dirty_in_row = true;
            float old_energy = pixel->energy;
            
            // Recalculate forward energy for this pixel
            float new_energy = calculate_forward_energy_for_pixel(packed_pixels, x, y, width, height);
            pixel->energy = new_energy;
            pixel->energyDirty = false;
            
            // If energy changed significantly, mark 3 pixels below as dirty
            const float energy_threshold = 0.001f;
            if (std::abs(new_energy - old_energy) > energy_threshold && y < height - 1) {
                for (int dx = -1; dx <= 1; ++dx) {
                    int child_x = x + dx;
                    if (child_x >= 0 && child_x < width) {
                        packed_pixels[child_x][y + 1]->energyDirty = true;
                    }
                }
            }
        }
        
        // Early termination: if no dirty pixels in this row, we're done
        if (!any_dirty_in_row) {
            break;
        }
    }
}

float SeamCarving::calculate_forward_energy_for_pixel(
    const std::vector<std::vector<PixelCore*>>& packed_pixels,
    int x, int y, int width, int height) {
    
    PixelCore* pixel = packed_pixels[x][y];
    float energy = pixel->importance_current;
    
    if (y > 0) {
        // Forward energy: cost of removing this pixel
        float removal_cost = 0.0f;
        
        // Cost of connecting left and right neighbors
        if (x > 0 && x < width - 1) {
            float left = packed_pixels[x - 1][y]->importance_current;
            float right = packed_pixels[x + 1][y]->importance_current;
            removal_cost += std::abs(right - left);
        }
        
        // Cost of connecting to neighbors above
        if (x > 0) {
            float above_left = packed_pixels[x - 1][y - 1]->importance_current;
            float current_left = packed_pixels[x - 1][y]->importance_current;
            removal_cost += std::abs(above_left - current_left);
        }
        
        if (x < width - 1) {
            float above_right = packed_pixels[x + 1][y - 1]->importance_current;
            float current_right = packed_pixels[x + 1][y]->importance_current;
            removal_cost += std::abs(above_right - current_right);
        }
        
        energy += removal_cost * 0.5f;
    }
    
    return energy;
}

void SeamCarving::invalidate_seam(
    std::vector<std::vector<PixelCore*>>& packed_pixels,
    std::vector<std::vector<bool>>& pixel_validity,
    int width, int height) {
    
    if (width <= 1 || height <= 1) return;
    
    // Find minimum energy seam (existing logic)
    std::vector<int> seam(height);
    
    // Start from bottom row - find minimum energy pixel
    int current_x = 0;
    for (int x = 1; x < width; ++x) {
        if (packed_pixels[x][height-1]->energy < packed_pixels[current_x][height-1]->energy) {
            current_x = x;
        }
    }
    seam[height-1] = current_x;
    
    // Build seam path upward with pointer chaining
    PixelCore* current_pixel = packed_pixels[current_x][height-1];
    current_pixel->seam_down = nullptr;
    
    for (int y = height - 2; y >= 0; --y) {
        int best_x = current_x;
        float min_energy = packed_pixels[current_x][y]->energy;
        
        // Check neighbors (left, center, right)
        for (int dx = -1; dx <= 1; ++dx) {
            int check_x = current_x + dx;
            if (check_x >= 0 && check_x < width) {
                float energy = packed_pixels[check_x][y]->energy;
                if (energy < min_energy) {
                    min_energy = energy;
                    best_x = check_x;
                }
            }
        }
        
        // Move to next pixel and build chain
        PixelCore* previous_pixel = current_pixel;
        current_x = best_x;
        current_pixel = packed_pixels[current_x][y];
        seam[y] = current_x;
        
        // Link seam pointers
        current_pixel->seam_down = previous_pixel;
        previous_pixel->seam_up = current_pixel;
        
        // Invalidate pixel using stored coordinates
        pixel_validity[current_pixel->original_x][current_pixel->original_y] = false;
    }
    
    // Finish seam chain at top
    current_pixel->seam_up = nullptr;
    
    // CHRISTMAS TREE INITIALIZATION: Mark adjacent pixels at top as dirty
    int top_seam_x = seam[0];
    for (int dx = -1; dx <= 1; dx += 2) {  // Only left (-1) and right (+1), not center
        int adj_x = top_seam_x + dx;
        if (adj_x >= 0 && adj_x < width) {
            packed_pixels[adj_x][0]->energyDirty = true;
        }
    }
    
    // std::cout << "[SeamCarving] Seam removed, marked adjacent pixels as dirty for next iteration" << std::endl;
}