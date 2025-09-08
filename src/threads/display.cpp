#include "display.hpp"
#include <iostream>

DisplayThread::DisplayThread(SharedData& data, OpenCV& camera_ref, std::unique_ptr<OutputController> controller)
    : shared_data(data), camera(camera_ref), output_controller(std::move(controller)) {
    
    frame_duration = std::chrono::microseconds(static_cast<int>(1000000.0 / target_fps));
    // Remove temp_filtered - not needed anymore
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
        
        cv::Mat original = shared_data.get_original_frame();
        cv::Mat packed = shared_data.get_packed_frame();
        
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