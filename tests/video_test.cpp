#include "../src/core/data.hpp"
#include "../src/threads/display.hpp"
#include "../src/threads/retarget.hpp"  // ADD THIS
#include "../src/output/controllers.hpp"
#include "../src/utils/opencv.hpp"
#include <iostream>
#include <filesystem>

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [video_path]" << std::endl;
    std::cout << "  video_path: Path to video file (optional)" << std::endl;
    std::cout << "  If no path provided, searches data/ folder" << std::endl;
    std::cout << "  Supported formats: .mp4, .avi, .mov, .mkv, .wmv, .flv" << std::endl;
}

std::vector<std::string> find_video_files(const std::string& folder) {
    std::vector<std::string> videos;
    if (!std::filesystem::exists(folder)) {
        std::cout << "Data folder not found: " << folder << std::endl;
        return videos;
    }
    
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.is_regular_file()) {
            std::string ext = entry.path().extension().string();
            std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
            
            if (ext == ".mp4" || ext == ".avi" || ext == ".mov" || 
                ext == ".mkv" || ext == ".wmv" || ext == ".flv") {
                videos.push_back(entry.path().string());
            }
        }
    }
    return videos;
}

bool test_video(const std::string& video_path) {
    std::cout << "\n--- Testing: " << video_path << " ---" << std::endl;
    
    OpenCV video_player;
    if (!video_player.init_video(video_path)) {
        std::cout << "Failed to open video: " << video_path << std::endl;
        return false;
    }
    
    SharedData shared_data;
    auto controller = std::make_unique<VideoTestController>();
    DisplayThread display(shared_data, video_player, std::move(controller));
    RetargetThread retarget(shared_data);  // ADD THIS
    
    double fps = video_player.get_actual_fps();
    if (fps <= 0) fps = 30.0;
    
    video_player.set_target_fps(fps);
    display.set_fps(60.0);
    
    // Set target width to remove significant amount of content
    int target_width = 400;  // ADD THIS
    retarget.set_target_width(target_width);          // ADD THIS
    
    display.start();
    retarget.start();  // ADD THIS
    
    std::cout << "Video: " << video_player.get_width() << "x" << video_player.get_height() 
              << " @ " << fps << " FPS" << std::endl;
    std::cout << "Target width: " << target_width << " (seam carving active)" << std::endl;  // UPDATE THIS
    std::cout << "Two windows: 'Original Video' and 'Packed Output'" << std::endl;
    std::cout << "Press 'q' or ESC to skip to next video" << std::endl;
    
    while (display.is_running()) {
        if (video_player.should_process_frame()) {
            if (video_player.get_next_frame()) {
                // std::cout << "End of video reached" << std::endl;
                // break;
                shared_data.update_original_frame(video_player.get_current_frame());
            }

            // shared_data.update_original_frame(video_player.get_current_frame());
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    display.stop();
    retarget.stop();  // ADD THIS
    video_player.release();
    return true;
}

int main(int argc, char* argv[]) {
    try {
        std::cout << "=== Video Test with Seam Carving ===" << std::endl;  // UPDATE THIS
        
        std::vector<std::string> videos_to_test;
        
        if (argc >= 2) {
            std::string video_path = argv[1];
            
            if (!std::filesystem::exists(video_path)) {
                std::cerr << "Error: Video file not found: " << video_path << std::endl;
                print_usage(argv[0]);
                return 1;
            }
            
            videos_to_test.push_back(video_path);
            std::cout << "Testing single video: " << video_path << std::endl;
            
        } else {
            std::cout << "No video path provided, searching data/ folder..." << std::endl;
            videos_to_test = find_video_files("../data");
            
            if (videos_to_test.empty()) {
                std::cout << "No video files found in data/ folder" << std::endl;
                print_usage(argv[0]);
                return 1;
            }
            
            std::cout << "Found " << videos_to_test.size() << " video(s):" << std::endl;
            for (const auto& video : videos_to_test) {
                std::cout << "  " << video << std::endl;
            }
        }
        
        // Test each video
        int successful_tests = 0;
        for (const auto& video_path : videos_to_test) {
            if (test_video(video_path)) {
                successful_tests++;
            }
        }
        
        std::cout << "\n=== Test Summary ===" << std::endl;
        std::cout << "Videos tested: " << videos_to_test.size() << std::endl;
        std::cout << "Successful: " << successful_tests << std::endl;
        std::cout << "Failed: " << (videos_to_test.size() - successful_tests) << std::endl;
        
        return (successful_tests > 0) ? 0 : 1;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}