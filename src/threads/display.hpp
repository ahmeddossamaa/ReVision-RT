#pragma once
#include "../core/data.hpp"
#include "../utils/opencv.hpp"
#include "../output/controllers.hpp"
#include <thread>
#include <atomic>
#include <chrono>
#include <memory>

class DisplayThread {
private:
    SharedData& shared_data;
    OpenCV& camera;
    std::thread worker_thread;
    std::atomic<bool> running{false};
    
    std::unique_ptr<OutputController> output_controller;
    
    // Display settings
    double target_fps = 60.0;
    std::chrono::microseconds frame_duration;
    
    // Pre-allocated for pixel packing
    cv::Mat temp_filtered;
    
    // Performance tracking
    std::atomic<int> frames_rendered{0};

public:
    DisplayThread(SharedData& data, OpenCV& camera_ref, std::unique_ptr<OutputController> controller);
    ~DisplayThread();
    
    // Thread control
    void start();
    void stop();
    bool is_running() const;
    void set_fps(double fps);
    
    // Performance monitoring
    int get_frames_rendered() const { return frames_rendered.load(); }

private:
    void run_loop();
    cv::Mat pack_valid_pixels(const cv::Mat& frame);
};