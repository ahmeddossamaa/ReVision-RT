#pragma once
#include <mutex>
#include <atomic>

constexpr int MAX_WIDTH = 1920;
constexpr int MAX_HEIGHT = 1080;

struct PixelCore {
    float importance_base;
    float importance_current;
    bool energyDirty; 
    PixelCore* seam_up;
    PixelCore* seam_down;
    
    PixelCore() : importance_base(0.0f), importance_current(0.0f), 
                  energyDirty(true), seam_up(nullptr), seam_down(nullptr) {}
};

struct SharedData {
    bool (*isValid)[MAX_HEIGHT];
    float (*movement_history)[MAX_HEIGHT];
    PixelCore (*pixels)[MAX_HEIGHT];
    float (*rgb)[MAX_HEIGHT][3];
    float (*velocity_x)[MAX_HEIGHT];
    float (*energy)[MAX_HEIGHT];
    
    int current_width;
    int current_height;
    
    std::mutex rgb_mutex;
    std::mutex validity_mutex;
    std::mutex movement_mutex;
    
    std::atomic<bool> scene_changed{false};
    std::atomic<bool> carving_active{false};
    
    SharedData() : current_width(MAX_WIDTH), current_height(MAX_HEIGHT) {
        isValid = new bool[MAX_WIDTH][MAX_HEIGHT];
        movement_history = new float[MAX_WIDTH][MAX_HEIGHT];
        pixels = new PixelCore[MAX_WIDTH][MAX_HEIGHT];
        rgb = new float[MAX_WIDTH][MAX_HEIGHT][3];
        velocity_x = new float[MAX_WIDTH][MAX_HEIGHT];
        energy = new float[MAX_WIDTH][MAX_HEIGHT];
        
        for (int x = 0; x < MAX_WIDTH; ++x) {
            for (int y = 0; y < MAX_HEIGHT; ++y) {
                isValid[x][y] = true;
                movement_history[x][y] = 0.0f;
                for (int c = 0; c < 3; ++c) {
                    rgb[x][y][c] = 0.0f;
                }
                velocity_x[x][y] = 0.0f;
                energy[x][y] = 0.0f;
            }
        }
    }
    
    ~SharedData() {
        delete[] isValid;
        delete[] movement_history;
        delete[] pixels;
        delete[] rgb;
        delete[] velocity_x;
        delete[] energy;
    }
};