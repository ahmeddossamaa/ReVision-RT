#include "../src/core/data.hpp"
#include "../src/threads/display.hpp"
#include "../src/threads/retarget.hpp"  // ADD THIS
#include "../src/output/controllers.hpp"
#include "../src/utils/opencv.hpp"
#include <iostream>

int main() {
    try {
        std::cout << "=== Camera Test (Dual Windows + Seam Carving) ===" << std::endl;
        
        OpenCV camera;
        if (!camera.init_camera(0)) {
            std::cerr << "Failed to initialize camera" << std::endl;
            return 1;
        }
        
        SharedData shared_data;
        auto controller = std::make_unique<CameraTestController>();
        DisplayThread display(shared_data, camera, std::move(controller));
        RetargetThread retarget(shared_data);  // ADD THIS
        
        camera.set_target_fps(30.0);
        display.set_fps(60.0);
        
        // Set target width smaller than camera resolution
        int target_width = camera.get_width() / 2;  // Remove half the width
        retarget.set_target_width(target_width);    // ADD THIS
        
        display.start();
        retarget.start();  // ADD THIS
        
        std::cout << "Camera: " << camera.get_width() << "x" << camera.get_height() << std::endl;
        std::cout << "Target width: " << target_width << " (will carve seams automatically)" << std::endl;
        std::cout << "Two windows: 'Original Camera' and 'Packed Camera'" << std::endl;
        std::cout << "Press 'q' or ESC in any window to quit." << std::endl;
        
        while (display.is_running()) {
            if (camera.should_process_frame()) {
                if (!camera.get_next_frame()) {
                    std::cout << "Lost camera feed" << std::endl;
                    break;
                }
                
                shared_data.update_original_frame(camera.get_current_frame());
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(1));  // Uncomment this
        }
        
        display.stop();
        retarget.stop();  // ADD THIS
        std::cout << "Camera test completed" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}