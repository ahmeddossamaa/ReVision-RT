#pragma once
#include <vector>
#include <atomic>
#include <memory>
#include <iostream>

constexpr int MAX_WIDTH = 1920;
constexpr int MAX_HEIGHT = 1080;

// Core pixel data for seam carving algorithm
struct PixelCore {
    float importance_base;      // Static importance (depth+saliency+sobel)
    float importance_current;   // Dynamic importance (includes motion)
    bool energyDirty;          // Needs energy recalculation
    PixelCore* seam_up;        // Pointer to pixel above in seam
    PixelCore* seam_down;      // Pointer to pixel below in seam
    
    PixelCore() : importance_base(0.0f), importance_current(0.0f), 
                  energyDirty(true), seam_up(nullptr), seam_down(nullptr) {}
};

// Thread-safe shared data with hybrid stack/heap allocation
class SharedData {
private:
    // === HIGH FREQUENCY DATA - STACK ALLOCATED ===
    // Atomic counters for thread coordination (hot data, tiny size)
    std::atomic<uint64_t> motion_generation{0};        // New motion analysis ready
    std::atomic<uint64_t> carving_generation{0};       // New seam carving complete
    
    // Current image dimensions after carving (accessed every frame)
    std::atomic<int> current_width{MAX_WIDTH};
    std::atomic<int> current_height{MAX_HEIGHT};
    
    // System state flags (tiny, frequently checked)
    std::atomic<bool> scene_changed{false};            // Motion detected scene change
    std::atomic<bool> carving_active{false};           // Seam carving in progress
    
    // Pixel validity map (2MB) - updated by seam carving, read by display
    std::vector<std::vector<bool>> pixel_validity;
    
    // Motion detection data (8MB each) - updated at 4fps
    std::vector<std::vector<float>> movement_history;
    std::vector<std::vector<float>> velocity_x;
    std::vector<std::vector<float>> velocity_y;
    
    // Seam carving core data (83MB + 8MB) - updated at 2fps
    std::vector<std::vector<PixelCore>> pixels;
    std::vector<std::vector<float>> energy;

public:
    // === CONSTRUCTOR ===
    SharedData() {
        std::cout << "[SharedData] Initializing heap-allocated arrays..." << std::endl;
        initialize_arrays();
        std::cout << "[SharedData] Initialization complete" << std::endl;
    }
    
    // === MOTION DATA ACCESS (Motion Detection Thread) ===
    auto& get_movement_history() { return movement_history; }
    auto& get_velocity_x() { return velocity_x; }
    auto& get_velocity_y() { return velocity_y; }
    auto& get_pixels() { return pixels; }
    
    void publish_motion_update() {
        motion_generation.fetch_add(1, std::memory_order_release);
    }
    
    // === SEAM CARVING ACCESS ===
    auto& get_energy() { return energy; }
    
    void update_pixel_validity(const std::vector<std::vector<bool>>& validity) {
        pixel_validity = validity;
        carving_generation.fetch_add(1, std::memory_order_release);
    }
    
    // === DISPLAY ACCESS (Display Thread) ===
    const auto& get_pixel_validity() const { return pixel_validity; }
    
    // === ATOMIC ACCESS (All Threads - Stack Data) ===
    uint64_t get_motion_generation() const { return motion_generation.load(std::memory_order_acquire); }
    uint64_t get_carving_generation() const { return carving_generation.load(std::memory_order_acquire); }
    
    // Current dimensions (frequently accessed)
    int get_current_width() const { return current_width.load(); }
    int get_current_height() const { return current_height.load(); }
    void set_current_width(int width) { current_width.store(width); }
    void set_current_height(int height) { current_height.store(height); }
    
    // State flags
    bool is_scene_changed() const { return scene_changed.load(); }
    bool is_carving_active() const { return carving_active.load(); }
    void set_scene_changed(bool changed) { scene_changed.store(changed); }
    void set_carving_active(bool active) { carving_active.store(active); }

private:
    void initialize_arrays() {
        // Initialize validity map (1920 x 1080) - all initially valid
        pixel_validity.resize(MAX_WIDTH);
        for (int x = 0; x < MAX_WIDTH; ++x) {
            pixel_validity[x].resize(MAX_HEIGHT, true);
        }
        
        // Initialize motion data (1920 x 1080 each)
        movement_history.resize(MAX_WIDTH, std::vector<float>(MAX_HEIGHT, 0.0f));
        velocity_x.resize(MAX_WIDTH, std::vector<float>(MAX_HEIGHT, 0.0f));
        velocity_y.resize(MAX_WIDTH, std::vector<float>(MAX_HEIGHT, 0.0f));
        
        // Initialize seam carving data
        pixels.resize(MAX_WIDTH, std::vector<PixelCore>(MAX_HEIGHT));
        energy.resize(MAX_WIDTH, std::vector<float>(MAX_HEIGHT, 0.0f));
        
        std::cout << "[SharedData] Heap allocated ~" << calculate_memory_usage() << "MB" << std::endl;
    }
    
    int calculate_memory_usage() const {
        int rgb_size = MAX_WIDTH * MAX_HEIGHT * 3 * sizeof(float);           // ~25MB
        int validity_size = MAX_WIDTH * MAX_HEIGHT * sizeof(bool);           // ~2MB
        int motion_size = MAX_WIDTH * MAX_HEIGHT * sizeof(float) * 3;        // ~25MB (3 arrays)
        int pixels_size = MAX_WIDTH * MAX_HEIGHT * sizeof(PixelCore);        // ~83MB
        int energy_size = MAX_WIDTH * MAX_HEIGHT * sizeof(float);            // ~8MB
        
        return (rgb_size + validity_size + motion_size + pixels_size + energy_size) / (1024 * 1024);
    }
};