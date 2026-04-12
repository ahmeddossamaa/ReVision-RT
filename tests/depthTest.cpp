// tests/depthTest.cpp
#include "../src/algorithms/depthEstimator.hpp"
#include "../src/utils/logger.hpp"
#include <opencv2/opencv.hpp>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <image_path> [model_path]" << std::endl;
        std::cerr << "Default model: ../data/models/depth_anything_v2_vits.onnx" << std::endl;
        return 1;
    }
    
    Logger::setLevel(LogLevel::INFO);
    
    std::string imagePath = argv[1];
    std::string modelPath = (argc >= 3) ? argv[2] : "../data/models/depth_anything_v2_vits.onnx";
    
    Logger::info("Loading image: " + imagePath, "DepthTest");
    cv::Mat image = cv::imread(imagePath);
    
    if (image.empty()) {
        Logger::error("Failed to load image: " + imagePath, "DepthTest");
        return 1;
    }
    
    Logger::info("Image size: " + std::to_string(image.cols) + "x" + std::to_string(image.rows), "DepthTest");
    
    try {
        Logger::info("Loading depth model: " + modelPath, "DepthTest");
        DepthEstimator estimator(modelPath);
        
        Logger::info("Running depth estimation...", "DepthTest");
        cv::Mat depthMap = estimator.estimate(image);
        
        if (depthMap.empty()) {
            Logger::error("Depth estimation failed", "DepthTest");
            return 1;
        }
        
        Logger::info("Depth map size: " + std::to_string(depthMap.cols) + "x" + 
                    std::to_string(depthMap.rows), "DepthTest");
        
        // Convert to 8-bit for display
        cv::Mat depthVis;
        depthMap.convertTo(depthVis, CV_8U, 255.0);
        cv::applyColorMap(depthVis, depthVis, cv::COLORMAP_INFERNO);
        
        // Save outputs
        cv::imwrite("depth_grayscale.jpg", depthMap * 255);
        cv::imwrite("depth_colored.jpg", depthVis);
        Logger::info("Saved depth_grayscale.jpg and depth_colored.jpg", "DepthTest");
        
        // Create windows
        cv::namedWindow("Original Image", cv::WINDOW_NORMAL);
        cv::namedWindow("Depth Map", cv::WINDOW_NORMAL);
        
        // Resize windows to fit screen nicely
        int displayWidth = 800;
        int displayHeight = (displayWidth * image.rows) / image.cols;
        
        cv::resizeWindow("Original Image", displayWidth, displayHeight);
        cv::resizeWindow("Depth Map", displayWidth, displayHeight);
        
        // Position windows side by side
        cv::moveWindow("Original Image", 50, 50);
        cv::moveWindow("Depth Map", displayWidth + 100, 50);
        
        // Display
        cv::imshow("Original Image", image);
        cv::imshow("Depth Map", depthVis);
        
        Logger::info("Press any key to exit...", "DepthTest");
        cv::waitKey(0);
        
        cv::destroyAllWindows();
        
        return 0;
        
    } catch (const std::exception& e) {
        Logger::error("Error: " + std::string(e.what()), "DepthTest");
        return 1;
    }
}