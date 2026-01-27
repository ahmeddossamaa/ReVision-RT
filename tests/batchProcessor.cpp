#include "../src/core/data.hpp"
#include "../src/utils/parameterManager.hpp"
#include "../src/threads/carver.hpp"
#include "../src/threads/motion.hpp"
#include "../src/utils/frameProcessor.hpp"
#include "../src/algorithms/sobel.hpp"
#include "../src/algorithms/energyFuser.hpp"
#include "../src/utils/opencv.hpp"
#include "../src/utils/logger.hpp"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
#include <thread>

int processSingleVideo(const std::string& videoPath, float widthRatio) {
    OpenCV source;
    if (!source.init_video(videoPath)) return 1;
    if (!source.get_next_frame()) return 1;

    cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());
    if (scaled.empty()) return 1;

    std::filesystem::path inputPath(videoPath);
    std::string videoName = inputPath.stem().string();
    std::filesystem::path outputDir = std::filesystem::path("output") / videoName;
    std::filesystem::create_directories(outputDir);
    
    std::string outputPath = (outputDir / (videoName + ".mp4")).string();
    double fps = source.get_fps();
    int targetWidth = static_cast<int>(scaled.cols * widthRatio);

    SharedData sharedData;
    sharedData.allocate(scaled.cols, scaled.rows);
    sharedData.getInput() = scaled;
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    sharedData.getPreviousGray() = sharedData.getGray().clone();
    Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
    EnergyFuser::fuseEnergy(sharedData.getPixels(), scaled.cols, scaled.rows);
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());
    FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), sharedData.getPacked());

    ParameterManager params;
    CarverThread carver(sharedData, params);
    MotionThread motion(sharedData, params);

    // Start threads and carve ONLY the first frame
    carver.setTargetWidth(targetWidth);
    carver.start();
    motion.start();

    Logger::info("Carving first frame to target width...", "BatchProcessor");
    while (carver.getState() == CarverState::INITIAL_CARVING) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    Logger::info("First frame carved, entering maintenance mode", "BatchProcessor");
    
    // Stop threads - we don't need real-time processing for batch
    motion.stop();
    carver.stop();
    
    cv::Mat firstCarved;
    {
        std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
        firstCarved = sharedData.getPacked().clone();
    }

    if (firstCarved.empty()) {
        Logger::error("Failed to get first carved frame", "BatchProcessor");
        source.release();
        return 1;
    }

    // Use firstCarved dimensions, not a separate size calculation
    int carvedWidth = sharedData.getWidth();   // This will be 720
    int carvedHeight = sharedData.getHeight(); // This will be 450

    cv::VideoWriter writer(outputPath, cv::VideoWriter::fourcc('H', '2', '6', '4'), 
                        fps, cv::Size(carvedWidth, carvedHeight));
    if (!writer.isOpened()) {
        Logger::error("Failed to open video writer for " + videoPath, "BatchProcessor");
        source.release();
        return 1;
    }

    writer.write(firstCarved);
    int frameCount = 1;

    // Process rest of frames WITHOUT threads - just remap
    while (source.get_next_frame()) {
        Logger::info("Processing frame " + std::to_string(frameCount), "BatchProcessor");
        
        cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());
        if (scaled.empty()) {
            Logger::warn("Empty scaled frame, skipping", "BatchProcessor");
            continue;
        }

        cv::Mat remapped;
        FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), remapped);

        if (!remapped.empty()) {
            writer.write(remapped);
            frameCount++;
        }
        
        if (remapped.cols != firstCarved.cols || remapped.rows != firstCarved.rows) {
            Logger::warn("Size mismatch: " + std::to_string(remapped.cols) + "x" + std::to_string(remapped.rows) + 
                        " vs " + std::to_string(firstCarved.cols) + "x" + std::to_string(firstCarved.rows), "BatchProcessor");
            continue;
        }
        
        writer.write(remapped);
        frameCount++;
    }

    writer.release();
    source.release();

    Logger::info("Processed " + std::to_string(frameCount) + " frames -> " + outputPath, "BatchProcessor");
    return 0;
}

std::vector<std::string> findVideoFiles(const std::string& folder) {
    std::vector<std::string> videos;
    if (!std::filesystem::exists(folder)) {
        Logger::warn("Data folder not found: " + folder, "BatchProcessor");
        return videos;
    }
    
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (!entry.is_regular_file()) continue;
        
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        
        if (ext == ".mp4" || ext == ".avi" || ext == ".mov" || 
            ext == ".mkv" || ext == ".wmv" || ext == ".flv") {
            videos.push_back(entry.path().string());
            Logger::info("Found: " + entry.path().filename().string(), "BatchProcessor");
        }
    }
    
    return videos;
}

void printUsage(const char* programName) {
    Logger::info("Usage: " + std::string(programName) + " [video_path] [width_ratio]", "BatchProcessor");
    Logger::info("  video_path: Path to video file (optional)", "BatchProcessor");
    Logger::info("  width_ratio: Target width ratio (0.1-1.0, default 0.5)", "BatchProcessor");
    Logger::info("  If no path provided, processes all videos in data/", "BatchProcessor");
}

int main(int argc, char* argv[]) {
    try {
        Logger::setLevel(LogLevel::INFO);
        Logger::info("Batch Video Processor - Seam Carving", "BatchProcessor");
        
        if (argc < 3) {
            Logger::error("Usage: " + std::string(argv[0]) + " <width_ratio> <video_path>", "BatchProcessor");
            return 1;
        }
        
        float widthRatio = std::stof(argv[1]);
        widthRatio = std::clamp(widthRatio, 0.1f, 1.0f);
        
        std::string videoPath = argv[2];
        
        if (!std::filesystem::exists(videoPath)) {
            Logger::error("Video not found: " + videoPath, "BatchProcessor");
            return 1;
        }
        
        Logger::info("Processing: " + videoPath + " with ratio " + std::to_string(widthRatio), "BatchProcessor");
        
        if (processSingleVideo(videoPath, widthRatio) == 0) {
            Logger::info("Success!", "BatchProcessor");
            return 0;
        } else {
            Logger::error("Failed to process video", "BatchProcessor");
            return 1;
        }
        
    } catch (const std::exception& e) {
        Logger::error("Processing failed: " + std::string(e.what()), "BatchProcessor");
        return 1;
    }
}