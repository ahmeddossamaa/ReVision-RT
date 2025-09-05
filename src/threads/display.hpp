#pragma once
#include "../core/data.hpp"
#include "../utils/opencv.hpp"
#include <thread>
#include <atomic>
#include <chrono>
#include <opencv2/opencv.hpp>

constexpr int DISPLAY_WIDTH = 800;
constexpr int DISPLAY_HEIGHT = 450;

class DisplayThread {
private:
    SharedData& shared_data;
    OpenCV& camera;
    std::thread worker_thread;
    std::atomic<bool> running{false};
    
    // Performance settings
    double target_fps;
    std::chrono::microseconds frame_duration;
    
    // Pre-allocated display matrices (no runtime allocation)
    cv::Mat original_display;     // Full resolution original
    cv::Mat filtered_display;       // Seam filtered result  
    
    // Performance monitoring
    std::atomic<int> frames_rendered{0};
    std::atomic<double> avg_frame_time{0.0};
    
    // Last processed generation IDs
    uint64_t last_rgb_generation{0};
    uint64_t last_carving_generation{0};
    
    // Private methods
    void run_loop();
    void render_original_stream();
    void render_filtered_stream();
    bool should_render_frame();
    void update_performance_stats(double frame_time_ms);

public:
    DisplayThread(SharedData& data, OpenCV& camera_ref);
    ~DisplayThread();
    
    // Thread control
    void start();
    void stop();
    bool is_running() const;
    void set_fps(double fps);
    
    // Performance monitoring
    double get_avg_frame_time() const { return avg_frame_time.load(); }
    int get_frames_rendered() const { return frames_rendered.load(); }
    double get_actual_fps() const;
};