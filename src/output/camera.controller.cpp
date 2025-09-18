#include "camera.controller.hpp"
#include "../utils/logger.hpp"

// CameraTestController implementation
CameraTestController::CameraTestController() {
    displayOriginal = cv::Mat::zeros(450, 800, CV_8UC3);
    displayPacked = cv::Mat::zeros(450, 800, CV_8UC3);
}

bool CameraTestController::initialize() {
    cv::namedWindow("Original Camera", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Packed Camera", cv::WINDOW_AUTOSIZE);
    
    cv::moveWindow("Original Camera", 100, 100);
    cv::moveWindow("Packed Camera", 950, 100);
    
    Logger::info("Dual windows initialized", "CameraTest");
    return true;
}

void CameraTestController::renderFrame(const cv::Mat& original, const cv::Mat& packed) {
    if (original.empty()) {
        Logger::warn("Original frame is empty", "CameraTest");
        return;
    }
    
    if (packed.empty()) {
        Logger::warn("Packed frame is empty", "CameraTest");
        return;
    }
    
    // REMOVE RESIZING - just show actual size
    cv::imshow("Original Camera", original);
    cv::imshow("Packed Camera", packed);
}

bool CameraTestController::handleEvents() {
    char key = cv::waitKey(1);
    if (key == 'q' || key == 27) {
        Logger::info("Quit key pressed", "CameraTest");
        return false;
    }
    return true;
}

void CameraTestController::cleanup() {
    cv::destroyWindow("Original Camera");
    cv::destroyWindow("Packed Camera");
    Logger::info("Windows closed", "CameraTest");
}