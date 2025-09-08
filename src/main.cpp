#include <iostream>
#include <chrono>
#include <thread>
#include "core/data.hpp"
#include "threads/display.hpp"
#include "utils/opencv.hpp"
#include "utils/config.hpp"

class SeamCarvingApp {
private:
    SharedData shared_data;
    DisplayThread display_thread;
    OpenCV camera;
    Config& config;
    
    // Application state
    std::atomic<bool> app_running{true};
    int frame_counter{0};
    
public:
    SeamCarvingApp() 
        : camera(), display_thread(shared_data, camera), config(Config::get()) {
    }
    
    bool initialize() {
        std::cout << "=== Motion-Adaptive Seam Carving System ===" << std::endl;
        
        // Load configuration
        if (!config.load_from_file("config.ini")) {
            std::cout << "Using default configuration" << std::endl;
        }
        
        // Initialize camera
        if (!camera.init_camera(0)) {
            std::cerr << "Error: Could not initialize camera" << std::endl;
            return false;
        }
        
        std::cout << "Camera: " << camera.get_width() << "x" << camera.get_height() 
                  << " @ " << camera.get_actual_fps() << " FPS" << std::endl;
        
        // Configure camera and display
        camera.set_target_fps(30.0);
        display_thread.set_fps(config.frequencies.display_fps);
        
        return true;
    }
    
    void run() {
        // Start display thread
        display_thread.start();
        
        std::cout << "System started. Press 'q' in any window to quit." << std::endl;
        std::cout << "Display target FPS: " << config.frequencies.display_fps << std::endl;
        
        auto app_start_time = std::chrono::steady_clock::now();
        auto last_stats_time = app_start_time;
        
        // Main camera processing loop
        while (app_running.load() && display_thread.is_running()) {
            char key = cv::waitKey(1);
            switch(key) {
                case 'q':
                case 27:  // ESC
                    app_running = false;
                    break;
                case 's':
                    display_thread.toggle_stats();
                    break;
            }

            if (camera.should_process_frame()) {
                if (!camera.get_next_frame()) {
                    std::cerr << "Warning: Lost camera feed" << std::endl;
                    break;
                }
                
                // Convert camera frame to our format
                frame_counter++;
                
                // Print stats every 5 seconds
                auto now = std::chrono::steady_clock::now();
                if (now - last_stats_time >= std::chrono::seconds(5)) {
                    print_performance_stats(now - app_start_time);
                    last_stats_time = now;
                }
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        
        // Cleanup
        display_thread.stop();
        camera.release();
    }
    
private:
    void print_performance_stats(std::chrono::steady_clock::duration runtime) {
        auto runtime_seconds = std::chrono::duration_cast<std::chrono::seconds>(runtime).count();
        double camera_fps = static_cast<double>(frame_counter) / runtime_seconds;
        double display_fps = display_thread.get_actual_fps();
        
        std::cout << "\n=== Performance Stats ===" << std::endl;
        std::cout << "Runtime: " << runtime_seconds << "s" << std::endl;
        std::cout << "Camera FPS: " << camera_fps << std::endl;
        std::cout << "Display FPS: " << display_fps << std::endl;
        std::cout << "Frames processed: " << frame_counter << std::endl;
        std::cout << "Display frames: " << display_thread.get_frames_rendered() << std::endl;
        std::cout << "Current width: " << shared_data.get_current_width() << std::endl;
        std::cout << "========================\n" << std::endl;
    }
};

int main(int argc, char* argv[]) {
    try {
        SeamCarvingApp app;
        
        if (!app.initialize()) {
            return 1;
        }
        
        app.run();
        
        std::cout << "Application closed successfully" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}