#pragma once
#include <vector>
#include <atomic>
#include <memory>
#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <opencv2/opencv.hpp>

constexpr int MAX_WIDTH = 800;
constexpr int MAX_HEIGHT = 450;

// Core pixel data for seam carving algorithm
struct PixelCore {
    float importance_base;      // Static importance (depth+saliency+sobel)
    float importance_current;   // Dynamic importance (includes motion)
    float energy;              // Final energy for seam finding
    bool energyDirty;          // Needs energy recalculation
    PixelCore* seam_up;        // Pointer to pixel above in seam
    PixelCore* seam_down;      // Pointer to pixel below in seam      
    int original_x;            // Original coordinate in full frame
    int original_y;            // Original coordinate in full frame
    
    PixelCore() : importance_base(0.0f), importance_current(0.0f), energy(0.0f),
                  energyDirty(true), seam_up(nullptr), seam_down(nullptr),
                  original_x(-1), original_y(-1) {}
};

// Thread-safe shared data with hybrid stack/heap allocation
class SharedData {
private:
    // === HIGH FREQUENCY DATA ===
    cv::Mat current_original;
    cv::Mat current_grayscale;          // For motion thread
    cv::Mat current_packed;
    std::vector<std::vector<PixelCore*>> current_packed_pixel_ptrs;  // Pointers to original pixels
    
    bool initialized = false;           // Track first frame initialization
    bool packed_initialized = false;
    
    // Atomic counters for thread coordination
    std::atomic<uint64_t> motion_generation{0};
    std::atomic<uint64_t> carving_generation{0};
    
    // Current image dimensions after carving
    std::atomic<int> current_width{MAX_WIDTH};
    std::atomic<int> current_height{MAX_HEIGHT};
    
    // System state flags
    std::atomic<bool> scene_changed{false};
    std::atomic<bool> carving_active{false};
    
    // Data arrays - will be resized on first frame
    std::vector<std::vector<bool>> pixel_validity;
    std::vector<std::vector<float>> movement_history;
    std::vector<std::vector<float>> velocity_x;
    std::vector<std::vector<float>> velocity_y;
    std::vector<std::vector<PixelCore>> pixels;
    std::vector<std::vector<float>> energy;

    mutable std::mutex data_mutex;
    std::atomic<int> work_pending{0};
public:
    SharedData();
    
    // === FRAME UPDATE ===
    void update_original_frame(const cv::Mat& frame);
    void update_pixel_validity(const std::vector<std::vector<bool>>& validity);
    
    // === DATA ACCESS ===
    cv::Mat get_original_frame() const { 
        std::lock_guard<std::mutex> lock(data_mutex);
        return current_original.clone(); 
    }
    cv::Mat get_grayscale_frame() const { return current_grayscale.clone(); }
    cv::Mat get_packed_frame() const { 
        std::lock_guard<std::mutex> lock(data_mutex);
        return current_packed.clone(); 
    }
    const auto& get_packed_pixel_ptrs() const { return current_packed_pixel_ptrs; }
    
    // Motion thread access
    auto& get_movement_history() { return movement_history; }
    auto& get_velocity_x() { return velocity_x; }
    auto& get_velocity_y() { return velocity_y; }
    auto& get_pixels() { return pixels; }
    
    void publish_motion_update();
    
    // Display access
    const auto& get_pixel_validity() const { return pixel_validity; }
    
    // Atomic access
    uint64_t get_motion_generation() const { return motion_generation.load(std::memory_order_acquire); }
    uint64_t get_carving_generation() const { return carving_generation.load(std::memory_order_acquire); }
    
    int get_current_width() const { return current_width.load(); }
    int get_current_height() const { return current_height.load(); }
    void set_current_width(int width) { current_width.store(width); }
    void set_current_height(int height) { current_height.store(height); }
    
    bool is_scene_changed() const { return scene_changed.load(); }
    bool is_carving_active() const { return carving_active.load(); }
    void set_scene_changed(bool changed) { scene_changed.store(changed); }
    void set_carving_active(bool active) { carving_active.store(active); }

    void add_work() { work_pending.fetch_add(1); }
    
    void set_work(int amount) { work_pending.store(amount); } 
    
    bool has_work() { return work_pending.load() > 0; }
    
    void consume_work() { 
        if (work_pending.load() > 0) {
            work_pending.fetch_sub(1);
        }
    }
    
    void wait_for_work() {
        while (work_pending.load() == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
private:
    void initialize_pixel_data(const cv::Mat& first_frame);
    void repack_frame();
    int calculate_memory_usage(int width, int height) const;
};