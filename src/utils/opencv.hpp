#pragma once
#include <opencv2/opencv.hpp>
#include <chrono>
#include <string>

class OpenCV {
private:
    cv::VideoCapture cap;
    cv::Mat current_frame;
    std::chrono::steady_clock::time_point last_frame_time;
    double target_fps;
    int frame_width, frame_height;
    bool initialized;

public:
    OpenCV();
    ~OpenCV();
    
    bool init_camera(int device_id = 0);
    bool init_video(const std::string& filename);
    bool init_stream(const std::string& url);
    
    bool get_next_frame();
    void extract_rgb(float rgb_array[][1080][3]);
    
    void set_target_fps(double fps);
    bool should_process_frame();
    
    int get_width() const;
    int get_height() const;
    bool is_ready() const;
    
    double get_actual_fps();
    void release();
};