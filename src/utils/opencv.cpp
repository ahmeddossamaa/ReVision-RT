#include "opencv.hpp"

OpenCV::OpenCV() : target_fps(30.0), initialized(false) {}

OpenCV::~OpenCV() {
    release();
}

bool OpenCV::init_camera(int device_id) {
    cap.open(device_id);
    if (!cap.isOpened()) return false;
    
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    initialized = true;
    return true;
}

bool OpenCV::init_video(const std::string& filename) {
    cap.open(filename);
    if (!cap.isOpened()) return false;
    
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    initialized = true;
    return true;
}

bool OpenCV::init_stream(const std::string& url) {
    cap.open(url);
    if (!cap.isOpened()) return false;
    
    frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
    initialized = true;
    return true;
}

bool OpenCV::get_next_frame() {
    if (!initialized) return false;
    return cap.read(current_frame);
}

void OpenCV::extract_rgb(float rgb_array[][1080][3]) {
    cv::Mat rgb_frame;
    cv::cvtColor(current_frame, rgb_frame, cv::COLOR_BGR2RGB);
    
    for (int y = 0; y < frame_height; ++y) {
        for (int x = 0; x < frame_width; ++x) {
            cv::Vec3b pixel = rgb_frame.at<cv::Vec3b>(y, x);
            rgb_array[x][y][0] = pixel[0] / 255.0f;
            rgb_array[x][y][1] = pixel[1] / 255.0f;
            rgb_array[x][y][2] = pixel[2] / 255.0f;
        }
    }
}

void OpenCV::set_target_fps(double fps) {
    target_fps = fps;
}

bool OpenCV::should_process_frame() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - last_frame_time).count();
    
    if (elapsed >= (1000.0 / target_fps)) {
        last_frame_time = now;
        return true;
    }
    return false;
}

int OpenCV::get_width() const {
    return frame_width;
}

int OpenCV::get_height() const {
    return frame_height;
}

bool OpenCV::is_ready() const {
    return initialized && cap.isOpened();
}

double OpenCV::get_actual_fps() {
    if (!initialized) return 0.0;
    return cap.get(cv::CAP_PROP_FPS);
}

void OpenCV::release() {
    if (cap.isOpened()) {
        cap.release();
    }
    initialized = false;
}