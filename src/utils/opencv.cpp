#include "opencv.hpp"
#include <iostream>

OpenCV::OpenCV() : target_fps(30.0) {
    last_frame_time = std::chrono::steady_clock::now();
}

OpenCV::~OpenCV() {
    release();
}

bool OpenCV::init_camera(int device_id) {
    cap.open(device_id);
    if (!cap.isOpened()) {
        std::cerr << "[OpenCV] Failed to open camera device " << device_id << std::endl;
        return false;
    }
    
    // Get frame properties
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    
    // Try to set a reasonable buffer size to reduce latency
    cap.set(cv::CAP_PROP_BUFFERSIZE, 1);
    
    initialized.store(true);
    std::cout << "[OpenCV] Camera initialized: " << frame_width << "x" << frame_height << std::endl;
    return true;
}

bool OpenCV::init_video(const std::string& filename) {
    cap.open(filename);
    if (!cap.isOpened()) {
        std::cerr << "[OpenCV] Failed to open video file: " << filename << std::endl;
        return false;
    }
    
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    
    initialized.store(true);
    std::cout << "[OpenCV] Video file opened: " << filename << " (" 
              << frame_width << "x" << frame_height << ")" << std::endl;
    return true;
}

bool OpenCV::init_stream(const std::string& url) {
    cap.open(url);
    if (!cap.isOpened()) {
        std::cerr << "[OpenCV] Failed to open stream: " << url << std::endl;
        return false;
    }
    
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    
    initialized.store(true);
    std::cout << "[OpenCV] Stream opened: " << url << " (" 
              << frame_width << "x" << frame_height << ")" << std::endl;
    return true;
}

bool OpenCV::get_next_frame() {
    if (!initialized.load()) {
        return false;
    }
    
    bool success = cap.read(current_frame);
    if (success) {
        frames_captured.fetch_add(1);
    }
    
    return success;
}

void OpenCV::set_target_fps(double fps) {
    target_fps = fps;
}

bool OpenCV::should_process_frame() {
    if (!initialized.load()) return false;
    
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(now - last_frame_time);
    auto target_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / target_fps));
    
    if (elapsed >= target_duration) {
        last_frame_time = now;
        return true;
    }
    
    return false;
}

double OpenCV::get_actual_fps() const {
    if (!initialized.load()) {
        return 0.0;
    }
    
    // Try to get FPS from capture device
    double fps = cap.get(cv::CAP_PROP_FPS);
    
    // If that fails, return our target FPS
    if (fps <= 0.0) {
        fps = target_fps;
    }
    
    return fps;
}

void OpenCV::release() {
    if (cap.isOpened()) {
        cap.release();
    }
    initialized.store(false);
    std::cout << "[OpenCV] Released camera/video source" << std::endl;
}

void OpenCV::reset() {
    cap.set(cv::CAP_PROP_POS_FRAMES, 0);
}