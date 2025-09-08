#include "display.hpp"
#include <iostream>

DisplayThread::DisplayThread(SharedData& data, OpenCV& camera_ref, std::unique_ptr<OutputController> controller)
    : shared_data(data), camera(camera_ref), output_controller(std::move(controller)) {
    
    frame_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / target_fps));
    temp_filtered = cv::Mat::zeros(MAX_HEIGHT, MAX_WIDTH, CV_8UC3);
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (!running.load()) {
        if (!output_controller->initialize()) {
            std::cerr << "[Display] Failed to initialize output controller" << std::endl;
            return;
        }
        running.store(true);
        worker_thread = std::thread(&DisplayThread::run_loop, this);
        std::cout << "[Display] Thread started at " << target_fps << " FPS" << std::endl;
    }
}

void DisplayThread::stop() {
    if (running.load()) {
        running.store(false);
        if (worker_thread.joinable()) {
            worker_thread.join();
        }
        output_controller->cleanup();
        std::cout << "[Display] Thread stopped" << std::endl;
    }
}

bool DisplayThread::is_running() const {
    return running.load();
}

void DisplayThread::set_fps(double fps) {
    target_fps = fps;
    frame_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / fps));
}

void DisplayThread::run_loop() {
    while (running.load()) {
        auto frame_start = std::chrono::steady_clock::now();
        
        cv::Mat original = camera.get_current_frame();
        cv::Mat packed = pack_valid_pixels(original);
        
        output_controller->render_frame(original, packed);
        
        // Handle events from controller - if it returns false, quit
        if (!output_controller->handle_events()) {
            running.store(false);
            break;
        }
        
        frames_rendered.fetch_add(1);
        
        auto frame_end = std::chrono::steady_clock::now();
        auto elapsed = frame_end - frame_start;
        
        if (elapsed < frame_duration) {
            std::this_thread::sleep_for(frame_duration - elapsed);
        }
    }
}

cv::Mat DisplayThread::pack_valid_pixels(const cv::Mat& frame) {
    if (frame.empty()) return cv::Mat();
    
    cv::Mat working_frame = frame;
    
    // Scale down oversized videos to fit our buffers
    if (frame.cols > MAX_WIDTH || frame.rows > MAX_HEIGHT) {
        double scale_x = static_cast<double>(MAX_WIDTH) / frame.cols;
        double scale_y = static_cast<double>(MAX_HEIGHT) / frame.rows;
        double scale = std::min(scale_x, scale_y);  // Maintain aspect ratio
        
        int new_width = static_cast<int>(frame.cols * scale);
        int new_height = static_cast<int>(frame.rows * scale);
        
        cv::resize(frame, working_frame, cv::Size(new_width, new_height));
        std::cout << "[Display] Scaled video from " << frame.cols << "x" << frame.rows 
                  << " to " << new_width << "x" << new_height << std::endl;
    }
    
    const auto& validity_map = shared_data.get_pixel_validity();
    int current_width = std::min(shared_data.get_current_width(), working_frame.cols);
    
    temp_filtered.setTo(cv::Scalar(0, 0, 0));
    
    for (int y = 0; y < working_frame.rows; ++y) {
        int write_x = 0;
        for (int read_x = 0; read_x < working_frame.cols && write_x < current_width; ++read_x) {
            if (read_x < static_cast<int>(validity_map.size()) && 
                y < static_cast<int>(validity_map[read_x].size()) && 
                validity_map[read_x][y]) {
                
                temp_filtered.at<cv::Vec3b>(y, write_x) = working_frame.at<cv::Vec3b>(y, read_x);
                ++write_x;
            }
        }
    }
    
    cv::Rect valid_region(0, 0, current_width, working_frame.rows);
    return temp_filtered(valid_region).clone();
}