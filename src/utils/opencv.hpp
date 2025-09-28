#pragma once
#include <opencv2/opencv.hpp>
#include <chrono>
#include <string>
#include <atomic>

class OpenCV {
private:
    cv::VideoCapture cap;
    cv::Mat current_frame;
    std::chrono::steady_clock::time_point last_frame_time;
    double target_fps;
    int frame_width, frame_height;
    std::atomic<bool> initialized{false};
    
    // Performance monitoring
    std::atomic<int> frames_captured{0};

public:
    OpenCV();
    ~OpenCV();
    
    // Initialization methods
    bool init_camera(int device_id = 0);
    bool init_video(const std::string& filename);
    bool init_stream(const std::string& url);
    
    // Frame capture
    bool get_next_frame();
    cv::Mat get_current_frame() const { return current_frame; }
    
    // Frame rate control
    void set_target_fps(double fps);
    bool should_process_frame();
    
    // Properties
    int get_width() const { return frame_width; }
    int get_height() const { return frame_height; }
    bool is_ready() const { return initialized.load(); }
    double get_actual_fps() const;
    int get_frames_captured() const { return frames_captured.load(); }
    
    // Cleanup
    void release();
    void reset();
};