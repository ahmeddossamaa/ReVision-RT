#include "display.hpp"
#include <chrono>

DisplayThread::DisplayThread(SharedData& shared_data) 
    : data(shared_data), running(false), target_fps(60.0) {
    valid_positions.resize(MAX_HEIGHT);
    display_buffer = cv::Mat::zeros(MAX_HEIGHT, MAX_WIDTH, CV_8UC3);
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (!running.load()) {
        running = true;
        worker = std::thread(&DisplayThread::run_loop, this);
    }
}

void DisplayThread::stop() {
    running = false;
    if (worker.joinable()) {
        worker.join();
    }
}

bool DisplayThread::is_running() const {
    return running.load();
}

void DisplayThread::set_fps(double fps) {
    target_fps = fps;
}

void DisplayThread::run_loop() {
    auto frame_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / target_fps));
    
    while (running.load()) {
        auto start_time = std::chrono::steady_clock::now();
        
        scan_valid_pixels();
        extract_rgb_data();
        pack_display_buffer();
        render_frame();
        
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed = end_time - start_time;
        
        if (elapsed < frame_duration) {
            std::this_thread::sleep_for(frame_duration - elapsed);
        }
    }
}

void DisplayThread::scan_valid_pixels() {
    std::lock_guard<std::mutex> lock(data.validity_mutex);
    
    for (int y = 0; y < data.current_height; ++y) {
        valid_positions[y].clear();
        for (int x = 0; x < data.current_width; ++x) {
            if (data.isValid[x][y]) {
                valid_positions[y].push_back(x);
            }
        }
    }
}

void DisplayThread::extract_rgb_data() {
    std::lock_guard<std::mutex> lock(data.rgb_mutex);
    
    for (int y = 0; y < data.current_height; ++y) {
        int packed_x = 0;
        for (int original_x : valid_positions[y]) {
            if (packed_x < display_buffer.cols) {
                cv::Vec3b& pixel = display_buffer.at<cv::Vec3b>(y, packed_x);
                pixel[2] = static_cast<uchar>(data.rgb[original_x][y][0] * 255);
                pixel[1] = static_cast<uchar>(data.rgb[original_x][y][1] * 255);
                pixel[0] = static_cast<uchar>(data.rgb[original_x][y][2] * 255);
                ++packed_x;
            }
        }
        
        for (int remaining_x = packed_x; remaining_x < display_buffer.cols; ++remaining_x) {
            display_buffer.at<cv::Vec3b>(y, remaining_x) = cv::Vec3b(0, 0, 0);
        }
    }
}

void DisplayThread::pack_display_buffer() {
    int max_valid_width = 0;
    for (int y = 0; y < data.current_height; ++y) {
        max_valid_width = std::max(max_valid_width, static_cast<int>(valid_positions[y].size()));
    }
    
    if (max_valid_width > 0 && max_valid_width != display_buffer.cols) {
        display_buffer = cv::Mat::zeros(data.current_height, max_valid_width, CV_8UC3);
    }
}

void DisplayThread::render_frame() {
    if (!display_buffer.empty()) {
        cv::imshow("Motion-Adaptive Seam Carving", display_buffer);
        cv::waitKey(1);
    }
}