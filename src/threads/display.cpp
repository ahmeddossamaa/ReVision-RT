#include "display.hpp"
#include <iostream>

DisplayThread::DisplayThread(SharedData& data, OpenCV& camera_ref) 
    : shared_data(data), camera(camera_ref), target_fps(60.0) {
    
    frame_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / target_fps));
    
    original_display = cv::Mat::zeros(DISPLAY_HEIGHT, DISPLAY_WIDTH, CV_8UC3);
    filtered_display = cv::Mat::zeros(DISPLAY_HEIGHT, DISPLAY_WIDTH, CV_8UC3);
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (!running.load()) {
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
        cv::destroyAllWindows();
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

double DisplayThread::get_actual_fps() const {
    double ft = avg_frame_time.load();
    return ft > 0.0 ? 1000.0 / ft : 0.0;
}

void DisplayThread::run_loop() {
    cv::namedWindow("Original Stream", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Filtered Stream", cv::WINDOW_AUTOSIZE);
    
    auto last_stats_time = std::chrono::steady_clock::now();
    
    while (running.load()) {
        auto frame_start = std::chrono::steady_clock::now();
        
        if (should_render_frame()) {
            render_original_stream();
            render_filtered_stream();
            frames_rendered.fetch_add(1);
        }
        
        char key = cv::waitKey(1);
        if (key == 27 || key == 'q') {
            running.store(false);
            break;
        }
        
        auto frame_end = std::chrono::steady_clock::now();
        auto elapsed = frame_end - frame_start;
        
        if (frame_end - last_stats_time >= std::chrono::seconds(1)) {
            double frame_time = std::chrono::duration<double, std::milli>(elapsed).count();
            update_performance_stats(frame_time);
            last_stats_time = frame_end;
        }
        
        if (elapsed < frame_duration) {
            std::this_thread::sleep_for(frame_duration - elapsed);
        }
    }
}

bool DisplayThread::should_render_frame() {
    return true;
}

void DisplayThread::render_original_stream() {
    cv::Mat frame = camera.get_current_frame();
    if (!frame.empty()) {
        cv::resize(frame, original_display, cv::Size(DISPLAY_WIDTH, DISPLAY_HEIGHT));
        cv::imshow("Original Stream", original_display);
    }
}

void DisplayThread::render_filtered_stream() {
    cv::Mat frame = camera.get_current_frame();
    if (frame.empty()) return;
    
    const auto& validity_map = shared_data.get_pixel_validity();
    int current_width = shared_data.get_current_width();

    // In render_filtered_stream(), add this debug line:
    // std::cout << "current_width: " << current_width << ", frame.cols: " << frame.cols << std::endl;
    
    // Pack only valid pixels horizontally
    cv::Mat filtered_frame = cv::Mat::zeros(frame.rows, frame.cols, CV_8UC3);
    
    for (int y = 0; y < frame.rows; ++y) {
        int packed_x = 0;
        for (int x = 0; x < frame.cols && packed_x < current_width; ++x) {
            if (x < static_cast<int>(validity_map.size()) && 
                y < static_cast<int>(validity_map[x].size()) && 
                validity_map[x][y]) {
                
                filtered_frame.at<cv::Vec3b>(y, packed_x) = frame.at<cv::Vec3b>(y, x);
                ++packed_x;
            }
        }
    }
    
    cv::resize(filtered_frame, filtered_display, cv::Size(DISPLAY_WIDTH, DISPLAY_HEIGHT));
    cv::imshow("Filtered Stream", filtered_display);
}

void DisplayThread::update_performance_stats(double frame_time_ms) {
    const double alpha = 0.1;
    double current_avg = avg_frame_time.load();
    double new_avg = alpha * frame_time_ms + (1.0 - alpha) * current_avg;
    avg_frame_time.store(new_avg);
}