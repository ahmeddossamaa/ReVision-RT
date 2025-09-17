#include "../src/core/data.hpp"
#include "../src/threads/display.hpp"
#include "../src/threads/retarget.hpp"  // ADD THIS
#include "../src/output/controllers.hpp"
#include "../src/utils/opencv.hpp"
#include <iostream>
#include <filesystem>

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

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [video_path] [width_ratio]" << std::endl;
    std::cout << "  video_path: Path to video file (optional)" << std::endl;
    std::cout << "  width_ratio: Target width as ratio (0.1-1.0, default 0.5)" << std::endl;
    std::cout << "  If no path provided, searches data/ folder" << std::endl;
    std::cout << "  Supported formats: .mp4, .avi, .mov, .mkv, .wmv, .flv" << std::endl;
    std::cout << "  Examples:" << std::endl;
    std::cout << "    " << program_name << " video.mp4 0.3   # Remove 70% of width" << std::endl;
    std::cout << "    " << program_name << " 0.8             # Keep 80% of width" << std::endl;
}

bool test_video(const std::string& video_path, float width_ratio) {
    std::cout << "\n--- Testing: " << video_path << " (ratio: " << width_ratio << ") ---" << std::endl;
    
    OpenCV video_player;
    if (!video_player.init_video(video_path)) {
        std::cout << "Failed to open video: " << video_path << std::endl;
        return false;
    }
    
    SharedData shared_data;
    auto controller = std::make_unique<VideoTestController>();
    DisplayThread display(shared_data, video_player, std::move(controller));
    
    double fps = video_player.get_actual_fps();
    if (fps <= 0) fps = 30.0;
    
    video_player.set_target_fps(fps);
    display.set_fps(60.0);
    
    // Calculate target width based on SCALED frame size (not original)
    int original_width = video_player.get_width();
    int original_height = video_player.get_height();
    
    // Account for scaling that happens in scale_frame_if_needed()
    int scaled_width = original_width;
    int scaled_height = original_height;
    
    if (original_width > MAX_WIDTH || original_height > MAX_HEIGHT) {
        double scale = std::min((double)MAX_WIDTH / original_width, 
                               (double)MAX_HEIGHT / original_height);
        scaled_width = static_cast<int>(original_width * scale);
        scaled_height = static_cast<int>(original_height * scale);
    }
    
    int target_width = static_cast<int>(scaled_width * width_ratio);
    target_width = std::max(target_width, 50); // Minimum width sanity check
    
    RetargetThread retarget(shared_data);
    retarget.set_target_width(target_width);

    display.start();

    video_player.get_next_frame();
    shared_data.update_original_frame(video_player.get_current_frame());

    shared_data.set_work(scaled_width - target_width);
    retarget.start();
    
    std::cout << "Original: " << original_width << "x" << original_height << std::endl;
    std::cout << "Scaled: " << scaled_width << "x" << scaled_height << std::endl;
    std::cout << "Target width: " << target_width 
              << " (" << (int)((1.0f - width_ratio) * 100) << "% reduction)" << std::endl;
    std::cout << "Video FPS: " << fps << std::endl;
    std::cout << "Two windows: 'Original Video' and 'Packed Output'" << std::endl;
    std::cout << "Press 'q' or ESC to skip to next video" << std::endl;
    
    while (display.is_running()) {
        if (video_player.should_process_frame()) {
            if (video_player.get_next_frame()) {
                shared_data.update_original_frame(video_player.get_current_frame());
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    
    display.stop();
    retarget.stop();
    video_player.release();
    return true;
}

int main(int argc, char* argv[]) {
    try {
        std::cout << "=== Video Test with Dynamic Seam Carving ===" << std::endl;
        
        std::vector<std::string> videos_to_test;
        float width_ratio = 0.5f; // Default: keep 50% of width
        
        // Parse command line arguments
        if (argc >= 2) {
            std::string first_arg = argv[1];
            
            // Check if first argument is a ratio (starts with 0.)
            if (first_arg.find("0.") == 0) {
                width_ratio = std::stof(first_arg);
                width_ratio = std::clamp(width_ratio, 0.1f, 1.0f);
                
                std::cout << "No video path provided, searching data/ folder with ratio " << width_ratio << std::endl;
                videos_to_test = find_video_files("../data");
                
            } else {
                // First arg is video path
                if (!std::filesystem::exists(first_arg)) {
                    std::cerr << "Error: Video file not found: " << first_arg << std::endl;
                    print_usage(argv[0]);
                    return 1;
                }
                videos_to_test.push_back(first_arg);
                
                // Check for ratio as second argument
                if (argc >= 3) {
                    width_ratio = std::stof(argv[2]);
                    width_ratio = std::clamp(width_ratio, 0.1f, 1.0f);
                }
                
                std::cout << "Testing single video: " << first_arg << " with ratio " << width_ratio << std::endl;
            }
            
        } else {
            std::cout << "No arguments provided, searching data/ folder with default ratio " << width_ratio << std::endl;
            videos_to_test = find_video_files("../data");
        }
        
        if (videos_to_test.empty()) {
            std::cout << "No video files found" << std::endl;
            print_usage(argv[0]);
            return 1;
        }
        
        std::cout << "Found " << videos_to_test.size() << " video(s), target ratio: " << width_ratio << std::endl;
        
        // Test each video with the same ratio
        int successful_tests = 0;
        for (const auto& video_path : videos_to_test) {
            if (test_video(video_path, width_ratio)) {
                successful_tests++;
            }
        }
        
        std::cout << "\n=== Test Summary ===" << std::endl;
        std::cout << "Videos tested: " << videos_to_test.size() << std::endl;
        std::cout << "Successful: " << successful_tests << std::endl;
        std::cout << "Width ratio used: " << width_ratio << std::endl;
        
        return (successful_tests > 0) ? 0 : 1;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}