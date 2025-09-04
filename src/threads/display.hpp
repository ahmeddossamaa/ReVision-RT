#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>
#include <vector>
#include <opencv2/opencv.hpp>

class DisplayThread {
private:
    SharedData& data;
    std::thread worker;
    std::atomic<bool> running;
    double target_fps;
    
    cv::Mat display_buffer;
    std::vector<std::vector<int>> valid_positions;
    
    void run_loop();
    void scan_valid_pixels();
    void extract_rgb_data();
    void pack_display_buffer();
    void render_frame();

public:
    DisplayThread(SharedData& shared_data);
    ~DisplayThread();
    
    void start();
    void stop();
    bool is_running() const;
    void set_fps(double fps);
};