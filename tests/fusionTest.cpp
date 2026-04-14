// tests/fusionTest.cpp
#include "../src/algorithms/depthEstimator.hpp"
#include "../src/algorithms/u2NetEstimator.hpp"
#include "../src/algorithms/energyFusion.hpp"
#include "../src/algorithms/sobel.hpp"
#include "../src/utils/logger.hpp"
#include <opencv2/opencv.hpp>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <image_path> [depth_model_path]" << std::endl;
        std::cerr << "Default depth model: ../data/models/depth_anything_v2_vits.onnx" << std::endl;
        return 1;
    }
    
    Logger::setLevel(LogLevel::INFO);
    
    std::string imagePath = argv[1];
    std::string depthModelPath = (argc >= 3) ? argv[2] : "../data/models/depth_anything_v2_vits.onnx";
    
    Logger::info("Loading image: " + imagePath, "FusionTest");
    cv::Mat image = cv::imread(imagePath);
    
    if (image.empty()) {
        Logger::error("Failed to load image: " + imagePath, "FusionTest");
        return 1;
    }
    
    Logger::info("Image size: " + std::to_string(image.cols) + "x" + std::to_string(image.rows), "FusionTest");
    
    try {
        // 1. Depth estimation
        Logger::info("Computing depth map...", "FusionTest");
        DepthEstimator depthEstimator(depthModelPath);
        cv::Mat depthMap = depthEstimator.estimate(image);
        
        if (depthMap.empty()) {
            Logger::error("Depth estimation failed", "FusionTest");
            return 1;
        }
        
        // 2. U2Net estimation
        Logger::info("Computing u2net map...", "FusionTest");
        U2NetEstimator u2netEstimator("../data/models/u2net.onnx");
        cv::Mat u2netMap = u2netEstimator.estimate(image);
        
        if (u2netMap.empty()) {
            Logger::error("U2Net estimation failed", "FusionTest");
            return 1;
        }
        
        // 3. Gradient (Sobel)
        Logger::info("Computing gradient map...", "FusionTest");
        cv::Mat gray;
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        
        cv::Mat gradX, gradY;
        cv::Sobel(gray, gradX, CV_32F, 1, 0, 3);
        cv::Sobel(gray, gradY, CV_32F, 0, 1, 3);
        
        cv::Mat gradientMap;
        cv::magnitude(gradX, gradY, gradientMap);
        cv::normalize(gradientMap, gradientMap, 0, 1, cv::NORM_MINMAX);
        
        // 4. Fusion
        Logger::info("Fusing energy maps...", "FusionTest");
        EnergyFusion fusion;
        cv::Mat fusedEnergy = fusion.fuse(image, depthMap, u2netMap, gradientMap);
        
        if (fusedEnergy.empty()) {
            Logger::error("Energy fusion failed", "FusionTest");
            return 1;
        }
        
        // Convert all to 8-bit for visualization
        cv::Mat depthVis, u2netVis, gradientVis, fusedVis;
        depthMap.convertTo(depthVis, CV_8U, 255.0);
        u2netMap.convertTo(u2netVis, CV_8U, 255.0);
        gradientMap.convertTo(gradientVis, CV_8U, 255.0);
        fusedEnergy.convertTo(fusedVis, CV_8U, 255.0);
        
        // Apply colormaps
        cv::applyColorMap(depthVis, depthVis, cv::COLORMAP_INFERNO);
        cv::applyColorMap(u2netVis, u2netVis, cv::COLORMAP_HOT);
        cv::applyColorMap(gradientVis, gradientVis, cv::COLORMAP_JET);
        cv::applyColorMap(fusedVis, fusedVis, cv::COLORMAP_VIRIDIS);
        
        // Resize for consistent display
        cv::Size displaySize(640, 480);
        cv::Mat imageResized, depthResized, u2netResized, gradientResized, fusedResized;
        
        cv::resize(image, imageResized, displaySize);
        cv::resize(depthVis, depthResized, displaySize);
        cv::resize(u2netVis, u2netResized, displaySize);
        cv::resize(gradientVis, gradientResized, displaySize);
        cv::resize(fusedVis, fusedResized, displaySize);
        
        // Create 2x3 grid: [Original, Depth, U2Net]
        //                   [Gradient, Fused, Empty]
        cv::Mat row1, row2, grid;
        cv::hconcat(std::vector<cv::Mat>{imageResized, depthResized, u2netResized}, row1);
        cv::hconcat(std::vector<cv::Mat>{gradientResized, fusedResized, cv::Mat::zeros(displaySize, CV_8UC3)}, row2);
        cv::vconcat(std::vector<cv::Mat>{row1, row2}, grid);
        
        // Add labels
        cv::putText(grid, "Original", cv::Point(10, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        cv::putText(grid, "Depth", cv::Point(650, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        cv::putText(grid, "U2Net", cv::Point(1290, 30), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        cv::putText(grid, "Gradient", cv::Point(10, 510), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        cv::putText(grid, "Fused Energy", cv::Point(650, 510), cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 255, 255), 2);
        
        // Save outputs
        cv::imwrite("fusion_depth.jpg", depthVis);
        cv::imwrite("fusion_u2net.jpg", u2netVis);
        cv::imwrite("fusion_gradient.jpg", gradientVis);
        cv::imwrite("fusion_result.jpg", fusedVis);
        cv::imwrite("fusion_grid.jpg", grid);
        
        Logger::info("Saved all outputs (fusion_*.jpg)", "FusionTest");
        
        // Display
        cv::namedWindow("Energy Fusion Pipeline", cv::WINDOW_NORMAL);
        cv::resizeWindow("Energy Fusion Pipeline", 1920, 960);
        cv::imshow("Energy Fusion Pipeline", grid);
        
        Logger::info("Press any key to exit...", "FusionTest");
        cv::waitKey(0);
        
        cv::destroyAllWindows();
        
        return 0;
        
    } catch (const std::exception& e) {
        Logger::error("Error: " + std::string(e.what()), "FusionTest");
        return 1;
    }
}