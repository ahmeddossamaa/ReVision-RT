#include "../src/utils/appRunner.hpp"
#include "../src/output/video.controller.hpp"
#include "../src/utils/logger.hpp"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>

std::vector<std::string> findVideoFiles(const std::string& folder) {
    std::vector<std::string> videos;
    if (!std::filesystem::exists(folder)) {
        Logger::warn("Data folder not found: " + folder, "VideoTest");
        return videos;
    }
    
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;
        
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        if (ext == ".mp4" || ext == ".avi" || ext == ".mov" || 
            ext == ".mkv" || ext == ".wmv" || ext == ".flv") {
            videos.push_back(entry.path().string());
            Logger::info("Found video: " + entry.path().filename().string(), "VideoTest");
        }
    }
    
    return videos;
}

void printUsage(const char* programName) {
    Logger::info("Usage: " + std::string(programName) + " [video_path] [width_ratio]", "VideoTest");
    Logger::info("  video_path: Path to video file (optional)", "VideoTest");
    Logger::info("  width_ratio: Target width as ratio (0.1-1.0, default 0.5)", "VideoTest");
    Logger::info("  If no path provided, searches data/ folder", "VideoTest");
    Logger::info("  Supported formats: .mp4, .avi, .mov, .mkv, .wmv, .flv", "VideoTest");
    Logger::info("Examples:", "VideoTest");
    Logger::info("  " + std::string(programName) + " video.mp4 0.3   # Remove 70% of width", "VideoTest");
    Logger::info("  " + std::string(programName) + " 0.8             # Keep 80% of width", "VideoTest");
}

bool testVideo(const std::string& videoPath, float widthRatio) {
    Logger::info("Testing: " + videoPath + " (ratio: " + std::to_string(widthRatio) + ")", "VideoTest");
    
    auto controller = std::make_unique<VideoTestController>();
    int result = AppRunner::run(std::move(controller), false, widthRatio, videoPath);
    
    if (result != 0) {
        Logger::error("Failed to test video: " + videoPath, "VideoTest");
        return false;
    }
    
    Logger::info("Successfully completed: " + videoPath, "VideoTest");
    return true;
}

int main(int argc, char* argv[]) {
    try {
        Logger::setLevel(LogLevel::INFO);
        Logger::info("Video Test with Dynamic Seam Carving", "VideoTest");
        
        std::vector<std::string> videosToTest;
        float widthRatio = 0.5f; // Default: keep 50% of width
        
        // Parse command line arguments
        if (argc >= 2) {
            std::string firstArg = argv[1];
            
            // Check if first argument is a ratio (starts with 0.)
            if (firstArg.find("0.") == 0) {
                widthRatio = std::stof(firstArg);
                widthRatio = std::clamp(widthRatio, 0.1f, 1.0f);
                
                Logger::info("No video path provided, searching data/ folder with ratio " + std::to_string(widthRatio), "VideoTest");
                videosToTest = findVideoFiles("../data");
                
            } else {
                // First arg is video path
                if (!std::filesystem::exists(firstArg)) {
                    Logger::error("Video file not found: " + firstArg, "VideoTest");
                    printUsage(argv[0]);
                    return 1;
                }
                videosToTest.push_back(firstArg);
                
                // Check for ratio as second argument
                if (argc >= 3) {
                    widthRatio = std::stof(argv[2]);
                    widthRatio = std::clamp(widthRatio, 0.1f, 1.0f);
                }
                
                Logger::info("Testing single video: " + firstArg + " with ratio " + std::to_string(widthRatio), "VideoTest");
            }
            
        } else {
            Logger::info("No arguments provided, searching data/ folder with default ratio " + std::to_string(widthRatio), "VideoTest");
            videosToTest = findVideoFiles("../data");
        }
        
        if (videosToTest.empty()) {
            Logger::error("No video files found", "VideoTest");
            printUsage(argv[0]);
            return 1;
        }
        
        Logger::info("Found " + std::to_string(videosToTest.size()) + " video(s), target ratio: " + std::to_string(widthRatio), "VideoTest");
        
        // Test each video with the same ratio
        int successfulTests = 0;
        for (const auto& videoPath : videosToTest) {
            if (testVideo(videoPath, widthRatio)) {
                successfulTests++;
            }
        }
        
        Logger::info("Test Summary", "VideoTest");
        Logger::info("Videos tested: " + std::to_string(videosToTest.size()), "VideoTest");
        Logger::info("Successful: " + std::to_string(successfulTests), "VideoTest");
        Logger::info("Width ratio used: " + std::to_string(widthRatio), "VideoTest");
        
        return (successfulTests > 0) ? 0 : 1;
        
    } catch (const std::exception& e) {
        Logger::error("Test failed: " + std::string(e.what()), "VideoTest");
        return 1;
    }
}