#include "../../../src/threads/display.hpp"
#include "../../../src/utils/opencv.hpp"
#include <iostream>
#include <thread>
#include <chrono>
#include <filesystem>
#include <vector>
#include <string>

// Function to get all video files from data folder
std::vector<std::string> get_video_files() {
    std::vector<std::string> video_files;
    std::string data_folder = "../data";  // Relative to build directory
    
    if (!std::filesystem::exists(data_folder)) {
        std::cout << "Creating data folder: " << data_folder << std::endl;
        std::filesystem::create_directory(data_folder);
        std::cout << "Please add video files (.mp4, .avi, .mov) to the data folder" << std::endl;
        return video_files;
    }
    
    for (const auto& entry : std::filesystem::directory_iterator(data_folder)) {
        if (entry.is_regular_file()) {
            std::string extension = entry.path().extension().string();
            // Convert to lowercase for comparison
            std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
            
            if (extension == ".mp4" || extension == ".avi" || extension == ".mov" || 
                extension == ".mkv" || extension == ".wmv" || extension == ".flv") {
                video_files.push_back(entry.path().string());
                std::cout << "Found video: " << entry.path().filename() << std::endl;
            }
        }
    }
    
    return video_files;
}

void run_video_test() {
    std::cout << "=== Video File Test ===" << std::endl;
    
    // Get all video files from data folder
    auto video_files = get_video_files();
    
    if (video_files.empty()) {
        std::cout << "No video files found in data folder. Please add some video files." << std::endl;
        return;
    }
    
    // Test each video file
    for (const std::string& video_path : video_files) {
        std::cout << "\nTesting video: " << video_path << std::endl;
        
        OpenCV video_player;
        if (!video_player.init_video(video_path)) {
            std::cout << "Failed to open video: " << video_path << std::endl;
            continue;
        }
        
        SharedData shared_data;
        DisplayThread display(shared_data, video_player);
        
        // Set appropriate FPS
        double video_fps = video_player.get_actual_fps();
        if (video_fps <= 0) video_fps = 30.0; // Default fallback
        
        video_player.set_target_fps(video_fps);
        display.set_fps(60.0); // Display at 60fps for smooth rendering
        display.start();
        
        std::cout << "Playing video at " << video_fps << " FPS. Press 'q' to skip to next video." << std::endl;
        
        int frame_count = 0;
        int max_frames = static_cast<int>(video_fps * 10); // Play for 10 seconds max per video
        
        while (display.is_running() && frame_count < max_frames) {
            if (video_player.should_process_frame()) {
                if (!video_player.get_next_frame()) {
                    std::cout << "End of video reached" << std::endl;
                    break;
                }
                
                // Convert video frame to our format
                std::vector<std::vector<std::vector<float>>> rgb_data(MAX_WIDTH, 
                    std::vector<std::vector<float>>(MAX_HEIGHT, std::vector<float>(3, 0.0f)));
                
                cv::Mat frame = video_player.get_current_frame();
                int width = std::min(video_player.get_width(), MAX_WIDTH);
                int height = std::min(video_player.get_height(), MAX_HEIGHT);
                
                for (int y = 0; y < height; ++y) {
                    for (int x = 0; x < width; ++x) {
                        cv::Vec3b pixel = frame.at<cv::Vec3b>(y, x);
                        rgb_data[x][y][0] = pixel[2] / 255.0f; // R
                        rgb_data[x][y][1] = pixel[1] / 255.0f; // G
                        rgb_data[x][y][2] = pixel[0] / 255.0f; // B
                    }
                }
                
                frame_count++;
                
                // Simulate seam carving every 60 frames
                if (frame_count % 60 == 0) {
                    std::vector<std::vector<bool>> validity(MAX_WIDTH, std::vector<bool>(MAX_HEIGHT, true));
                    
                    // Progressive seam removal
                    int seams_to_remove = (frame_count / 60) * 20; // Remove 20 seams every 60 frames
                    seams_to_remove = std::min(seams_to_remove, 300); // Max 300 seams
                    
                    for (int seam = 0; seam < seams_to_remove; ++seam) {
                        int seam_x = 100 + seam;
                        if (seam_x < MAX_WIDTH) {
                            for (int y = 0; y < height; ++y) {
                                validity[seam_x][y] = false;
                            }
                        }
                    }
                    
                    shared_data.set_current_width(MAX_WIDTH - seams_to_remove);
                    shared_data.update_pixel_validity(validity);
                    
                    std::cout << "Frame " << frame_count << ": Removed " << seams_to_remove 
                              << " seams, width = " << shared_data.get_current_width() << std::endl;
                }
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        
        display.stop();
        video_player.release();
        
        std::cout << "Finished playing: " << video_path << std::endl;
        std::cout << "Processed " << frame_count << " frames" << std::endl;
    }
}

void run_pattern_test() {
    std::cout << "=== Pattern Test (Fallback) ===" << std::endl;
    
    // Create shared data and display thread
    SharedData shared_data;
    OpenCV dummy_camera;  // Add dummy camera for pattern test
    DisplayThread display(shared_data, dummy_camera);
    
    // Start display thread
    display.set_fps(30.0);
    display.start();
    
    std::cout << "Display thread started. Generating test patterns..." << std::endl;
    
    // Generate test patterns for 10 seconds
    for (int frame = 0; frame < 300; ++frame) {
        // Create colorful test pattern using vectors
        std::vector<std::vector<std::vector<float>>> test_rgb(MAX_WIDTH, 
            std::vector<std::vector<float>>(MAX_HEIGHT, std::vector<float>(3, 0.0f)));
        
        for (int x = 0; x < MAX_WIDTH; ++x) {
            for (int y = 0; y < MAX_HEIGHT; ++y) {
                // Create a more visible test pattern
                // Horizontal stripes with different colors
                if (y < MAX_HEIGHT / 3) {
                    // Red section
                    test_rgb[x][y][0] = 0.8f; // R
                    test_rgb[x][y][1] = 0.2f; // G  
                    test_rgb[x][y][2] = 0.2f; // B
                } else if (y < 2 * MAX_HEIGHT / 3) {
                    // Green section  
                    test_rgb[x][y][0] = 0.2f; // R
                    test_rgb[x][y][1] = 0.8f; // G  
                    test_rgb[x][y][2] = 0.2f; // B
                } else {
                    // Blue section
                    test_rgb[x][y][0] = 0.2f; // R
                    test_rgb[x][y][1] = 0.2f; // G  
                    test_rgb[x][y][2] = 0.8f; // B
                }
                
                // Add some moving elements
                float time_factor = frame * 0.02f;
                if ((x + static_cast<int>(time_factor * 50)) % 100 < 10) {
                    // Moving vertical white lines
                    test_rgb[x][y][0] = 1.0f;
                    test_rgb[x][y][1] = 1.0f;
                    test_rgb[x][y][2] = 1.0f;
                }
            }
        }
        
        // Simulate seam carving every 30 frames
        if (frame > 60 && frame % 30 == 0) {
            std::vector<std::vector<bool>> validity(MAX_WIDTH, std::vector<bool>(MAX_HEIGHT, true));
            
            // Remove some vertical seams
            int seams_removed = (frame - 60) / 30;
            seams_removed = std::min(seams_removed, 300);
            
            for (int seam = 0; seam < seams_removed; ++seam) {
                int seam_x = 200 + seam;
                if (seam_x < MAX_WIDTH) {
                    for (int y = 0; y < MAX_HEIGHT; ++y) {
                        validity[seam_x][y] = false;
                    }
                }
            }
            
            shared_data.set_current_width(MAX_WIDTH - seams_removed);
            shared_data.update_pixel_validity(validity);
            
            std::cout << "Frame " << frame << ": Removed " << seams_removed 
                      << " seams, width = " << shared_data.get_current_width() << std::endl;
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(33)); // ~30fps
    }
    
    std::cout << "Test pattern complete. Press 'q' in any window to exit." << std::endl;
    
    // Wait for user to quit
    while (display.is_running()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Print final stats
    std::cout << "\n=== Final Stats ===" << std::endl;
    std::cout << "Frames rendered: " << display.get_frames_rendered() << std::endl;
    std::cout << "Average FPS: " << display.get_actual_fps() << std::endl;
    std::cout << "Average frame time: " << display.get_avg_frame_time() << "ms" << std::endl;
    
    display.stop();
}

int main() {
    try {
        // First try to run video tests
        run_video_test();
        
        // If no videos found, run pattern test as fallback
        std::cout << "\nFalling back to pattern test..." << std::endl;
        run_pattern_test();
        
        std::cout << "\n🎉 All display tests completed!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}