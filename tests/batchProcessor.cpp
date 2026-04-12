#include "../src/core/data.hpp"
#include "../src/utils/parameterManager.hpp"
#include "../src/threads/carver.hpp"
#include "../src/threads/motion.hpp"
#include "../src/utils/frameProcessor.hpp"
#include "../src/algorithms/sobel.hpp"
#include "../src/algorithms/depthEstimator.hpp"
#include "../src/algorithms/u2NetEstimator.hpp"
#include "../src/algorithms/sobelEstimator.hpp"
#include "../src/algorithms/energyFusion.hpp"
#include "../src/utils/opencv.hpp"
#include "../src/utils/logger.hpp"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <algorithm>
#include <thread>
#include <chrono>

int processSingleVideo(const std::string& videoPath, float widthRatio) {
    auto totalStart = std::chrono::high_resolution_clock::now();
    
    OpenCV source;
    if (!source.init_video(videoPath)) return 1;
    if (!source.get_next_frame()) return 1;

    cv::Mat scaled = source.get_current_frame().clone();
    if (scaled.empty()) return 1;

    std::filesystem::path inputPath(videoPath);
    std::string videoName = inputPath.stem().string();
    std::filesystem::path outputDir = std::filesystem::path("output");
    std::filesystem::create_directories(outputDir);
    
    std::string outputPath = (outputDir / (videoName + ".mp4")).string();
    double fps = source.get_fps();
    int targetWidth = static_cast<int>(scaled.cols * widthRatio);

    SharedData sharedData;
    sharedData.allocate(scaled.cols, scaled.rows);
    
    // === FUSION PIPELINE ===
    Logger::info("Running fusion pipeline on first frame...", "BatchProcessor");
    
    // 1. Depth estimation
    auto depthStart = std::chrono::high_resolution_clock::now();
    Logger::info("Computing depth map...", "BatchProcessor");
    DepthEstimator depthEstimator("../data/models/depth_anything_v2_vits.onnx");
    cv::Mat depthMap = depthEstimator.estimate(scaled);
    auto depthEnd = std::chrono::high_resolution_clock::now();
    auto depthMs = std::chrono::duration_cast<std::chrono::milliseconds>(depthEnd - depthStart).count();
    Logger::info("Depth estimation took " + std::to_string(depthMs) + "ms", "BatchProcessor");
    
    if (depthMap.empty()) {
        Logger::error("Depth estimation failed", "BatchProcessor");
        return 1;
    }
    
    // 2. Saliency estimation
    auto saliencyStart = std::chrono::high_resolution_clock::now();
    Logger::info("Computing saliency map...", "BatchProcessor");
    U2NetEstimator saliencyEstimator("../data/models/u2net.onnx");
    cv::Mat saliencyMap = saliencyEstimator.estimate(scaled);
    auto saliencyEnd = std::chrono::high_resolution_clock::now();
    auto saliencyMs = std::chrono::duration_cast<std::chrono::milliseconds>(saliencyEnd - saliencyStart).count();
    Logger::info("Saliency estimation took " + std::to_string(saliencyMs) + "ms", "BatchProcessor");
    
    if (saliencyMap.empty()) {
        Logger::error("Saliency estimation failed", "BatchProcessor");
        return 1;
    }
    
    // 3. Gradient
    auto gradientStart = std::chrono::high_resolution_clock::now();
    Logger::info("Computing gradient map...", "BatchProcessor");
    SobelEstimator sobelEstimator;
    cv::Mat gradientMap = sobelEstimator.estimate(scaled);
    auto gradientEnd = std::chrono::high_resolution_clock::now();
    auto gradientMs = std::chrono::duration_cast<std::chrono::milliseconds>(gradientEnd - gradientStart).count();
    Logger::info("Gradient estimation took " + std::to_string(gradientMs) + "ms", "BatchProcessor");

    if (gradientMap.empty()) {
        Logger::error("Gradient estimation failed", "BatchProcessor");
        return 1;
    }
    
    // 4. Fusion
    auto fusionStart = std::chrono::high_resolution_clock::now();
    Logger::info("Fusing energy maps...", "BatchProcessor");
    EnergyFusion fusion;
    cv::Mat fusedEnergy = fusion.fuse(scaled, depthMap, saliencyMap, gradientMap);
    auto fusionEnd = std::chrono::high_resolution_clock::now();
    auto fusionMs = std::chrono::duration_cast<std::chrono::milliseconds>(fusionEnd - fusionStart).count();
    Logger::info("Energy fusion took " + std::to_string(fusionMs) + "ms", "BatchProcessor");
    
    cv::imwrite("debug_depth.jpg", depthMap * 255);
    cv::imwrite("debug_saliency.jpg", saliencyMap * 255);
    cv::imwrite("debug_gradient.jpg", gradientMap * 255);
    cv::imwrite("debug_fused.jpg", fusedEnergy * 255);

    if (fusedEnergy.empty()) {
        Logger::error("Energy fusion failed", "BatchProcessor");
        return 1;
    }
    
    // === APPLY FUSED ENERGY TO PIXELS ===
    auto applyStart = std::chrono::high_resolution_clock::now();
    Logger::info("Applying fused energy to pixel grid...", "BatchProcessor");
    auto& pixels = sharedData.getPixels();
    for (int x = 0; x < scaled.cols && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < scaled.rows && y < static_cast<int>(pixels[x].size()); ++y) {
            float energy = fusedEnergy.at<float>(y, x);
            pixels[x][y].importanceCurrent = energy;
            pixels[x][y].importanceBase = energy;
        }
    }
    auto applyEnd = std::chrono::high_resolution_clock::now();
    auto applyMs = std::chrono::duration_cast<std::chrono::milliseconds>(applyEnd - applyStart).count();
    Logger::info("Applying energy took " + std::to_string(applyMs) + "ms", "BatchProcessor");
    
    // === STANDARD INITIALIZATION ===
    sharedData.getInput() = scaled;
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    sharedData.getPreviousGray() = sharedData.getGray().clone();
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());

    ParameterManager params;
    CarverThread carver(sharedData, params);
    MotionThread motion(sharedData, params);

    // Start threads and carve ONLY the first frame
    carver.setTargetWidth(targetWidth);
    carver.start();
    motion.start();

    auto carvingStart = std::chrono::high_resolution_clock::now();
    Logger::info("Carving first frame to target width...", "BatchProcessor");
    while (carver.getState() == CarverState::INITIAL_CARVING) {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    auto carvingEnd = std::chrono::high_resolution_clock::now();
    auto carvingMs = std::chrono::duration_cast<std::chrono::milliseconds>(carvingEnd - carvingStart).count();
    Logger::info("Initial carving took " + std::to_string(carvingMs) + "ms", "BatchProcessor");
    Logger::info("First frame carved, entering maintenance mode", "BatchProcessor");
    
    // Get carved dimensions
    int carvedWidth = sharedData.getWidth();
    int carvedHeight = sharedData.getHeight();

    // Remap first frame AFTER carving
    cv::Mat firstCarved;
    {
        std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
        FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), firstCarved);
    }

    if (firstCarved.empty()) {
        Logger::error("Failed to remap first carved frame", "BatchProcessor");
        source.release();
        return 1;
    }

    Logger::info("First carved frame size: " + std::to_string(firstCarved.cols) + "x" + std::to_string(firstCarved.rows), "BatchProcessor");
    Logger::info("Writer expects: " + std::to_string(carvedWidth) + "x" + std::to_string(carvedHeight), "BatchProcessor");

    cv::VideoWriter writer(outputPath, cv::VideoWriter::fourcc('H', '2', '6', '4'), 
                          fps, cv::Size(carvedWidth, carvedHeight));
    if (!writer.isOpened()) {
        Logger::error("Failed to open video writer for " + videoPath, "BatchProcessor");
        source.release();
        return 1;
    }

    // Write first frame
    writer.write(firstCarved);
    int frameCount = 1;

    // Process remaining frames WITH maintenance
    auto processingStart = std::chrono::high_resolution_clock::now();
    int progressInterval = 100;
    
    while (source.get_next_frame()) {
        cv::Mat scaled = source.get_current_frame().clone();
        if (scaled.empty()) continue;

        // Update motion thread input
        {
            std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
            sharedData.getInput() = scaled;
            FrameProcessor::convertToGray(scaled, sharedData.getGray());
        }

        // Wait for maintenance processing
        std::this_thread::sleep_for(std::chrono::milliseconds(5));

        // Get maintained result
        cv::Mat remapped;
        {
            std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
            FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), remapped);
        }

        if (!remapped.empty()) {
            writer.write(remapped);
            frameCount++;
            
            if (frameCount % progressInterval == 0) {
                Logger::info("Processed " + std::to_string(frameCount) + " frames...", "BatchProcessor");
            }
        }
    }
    
    auto processingEnd = std::chrono::high_resolution_clock::now();
    auto processingMs = std::chrono::duration_cast<std::chrono::milliseconds>(processingEnd - processingStart).count();
    Logger::info("Processing " + std::to_string(frameCount - 1) + " frames took " + std::to_string(processingMs) + "ms", "BatchProcessor");

    // Stop threads
    motion.stop();
    carver.stop();

    writer.release();
    source.release();

    auto totalEnd = std::chrono::high_resolution_clock::now();
    auto totalMs = std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart).count();
    
    Logger::info("=== TIMING SUMMARY ===", "BatchProcessor");
    Logger::info("Depth: " + std::to_string(depthMs) + "ms", "BatchProcessor");
    Logger::info("Saliency: " + std::to_string(saliencyMs) + "ms", "BatchProcessor");
    Logger::info("Gradient: " + std::to_string(gradientMs) + "ms", "BatchProcessor");
    Logger::info("Fusion: " + std::to_string(fusionMs) + "ms", "BatchProcessor");
    Logger::info("Apply Energy: " + std::to_string(applyMs) + "ms", "BatchProcessor");
    Logger::info("Initial Carving: " + std::to_string(carvingMs) + "ms", "BatchProcessor");
    Logger::info("Frame Processing: " + std::to_string(processingMs) + "ms (" + 
                std::to_string(frameCount - 1) + " frames, " + 
                std::to_string((frameCount - 1) * 1000.0 / processingMs) + " fps)", "BatchProcessor");
    Logger::info("Total: " + std::to_string(totalMs) + "ms", "BatchProcessor");
    Logger::info("Processed " + std::to_string(frameCount) + " frames -> " + outputPath, "BatchProcessor");
    
    return 0;
}

int main(int argc, char* argv[]) {
    try {
        Logger::setLevel(LogLevel::INFO);
        Logger::info("Batch Video Processor - Seam Carving with Fusion", "BatchProcessor");
        
        if (argc < 3) {
            Logger::error("Usage: " + std::string(argv[0]) + " <width_ratio> <video1> [video2] ...", "BatchProcessor");
            Logger::info("Example: ./batchProcessor 0.75 3 5 10", "BatchProcessor");
            return 1;
        }
        
        float widthRatio = std::stof(argv[1]);
        widthRatio = std::clamp(widthRatio, 0.1f, 1.0f);
        
        std::string baseDir = "../data/datasets/dfk1";
        
        // Collect video paths
        std::vector<std::string> videoPaths;
        for (int i = 2; i < argc; ++i) {
            std::string videoName = argv[i];
            std::filesystem::path videoPath = std::filesystem::path(baseDir) / (videoName + ".mp4");
            
            if (!std::filesystem::exists(videoPath)) {
                Logger::warn("Video not found: " + videoPath.string(), "BatchProcessor");
                continue;
            }
            
            videoPaths.push_back(videoPath.string());
        }
        
        if (videoPaths.empty()) {
            Logger::error("No valid videos found", "BatchProcessor");
            return 1;
        }
        
        Logger::info("Processing " + std::to_string(videoPaths.size()) + 
                    " video(s) with ratio " + std::to_string(widthRatio), "BatchProcessor");
        
        int successCount = 0;
        int totalCount = videoPaths.size();
        
        for (const auto& videoPath : videoPaths) {
            Logger::info("Processing: " + videoPath, "BatchProcessor");
            
            if (processSingleVideo(videoPath, widthRatio) == 0) {
                successCount++;
                Logger::info("✓ Success: " + videoPath, "BatchProcessor");
            } else {
                Logger::error("✗ Failed: " + videoPath, "BatchProcessor");
            }
        }
        
        Logger::info("Completed: " + std::to_string(successCount) + "/" + 
                    std::to_string(totalCount) + " videos processed successfully", "BatchProcessor");
        
        return (successCount > 0) ? 0 : 1;
        
    } catch (const std::exception& e) {
        Logger::error("Processing failed: " + std::string(e.what()), "BatchProcessor");
        return 1;
    }
}