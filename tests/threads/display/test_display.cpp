#include "../../../src/utils/opencv.hpp"
#include "../../../src/threads/display.hpp"
#include "../../../src/core/data.hpp"
#include <iostream>
#include <thread>
#include <chrono>

void test_display_thread() {
    std::cout << "Initializing camera..." << std::endl;
    OpenCV camera;
    if (!camera.init_camera(0)) {
        std::cerr << "Failed to initialize camera" << std::endl;
        return;
    }
    std::cout << "Camera initialized: " << camera.get_width() << "x" << camera.get_height() << std::endl;
    
    std::cout << "Creating shared data..." << std::endl;
    SharedData shared_data;
    std::cout << "Creating display thread..." << std::endl;
    DisplayThread display(shared_data);
    
    std::cout << "Setting FPS..." << std::endl;
    camera.set_target_fps(30.0);
    display.set_fps(60.0);
    
    std::cout << "Creating windows..." << std::endl;
    
    cv::namedWindow("Original Camera", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Motion-Adaptive Seam Carving", cv::WINDOW_AUTOSIZE);
    
    std::cout << "Starting display thread..." << std::endl;
    display.start();
    std::cout << "Display thread started" << std::endl;
    
    int frame_count = 0;
    while (true) {
        if (camera.should_process_frame()) {
            if (!camera.get_next_frame()) break;
            
            {
                std::lock_guard<std::mutex> lock(shared_data.rgb_mutex);
                camera.extract_rgb(shared_data.rgb);
            }
            
            cv::Mat original_frame;
            cv::cvtColor(cv::Mat(camera.get_height(), camera.get_width(), CV_32FC3, shared_data.rgb), 
                        original_frame, cv::COLOR_RGB2BGR);
            original_frame.convertTo(original_frame, CV_8UC3, 255.0);
            cv::imshow("Original Camera", original_frame);
            
            if (frame_count > 60) {
                std::lock_guard<std::mutex> lock(shared_data.validity_mutex);
                for (int x = 100; x < 200; ++x) {
                    for (int y = 100; y < 200; ++y) {
                        if (x < shared_data.current_width && y < shared_data.current_height) {
                            shared_data.isValid[x][y] = false;
                        }
                    }
                }
            }
            
            if (frame_count > 120) {
                std::lock_guard<std::mutex> lock(shared_data.validity_mutex);
                for (int x = 300; x < 400; ++x) {
                    for (int y = 200; y < 300; ++y) {
                        if (x < shared_data.current_width && y < shared_data.current_height) {
                            shared_data.isValid[x][y] = false;
                        }
                    }
                }
            }
            
            ++frame_count;
        }
        
        char key = cv::waitKey(1);
        if (key == 27 || key == 'q') break;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    display.stop();
    cv::destroyAllWindows();
}