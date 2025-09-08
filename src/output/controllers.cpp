#include "controllers.hpp"
#include <iostream>

// CameraTestController implementation (now with dual windows)
CameraTestController::CameraTestController() {
    display_original = cv::Mat::zeros(450, 800, CV_8UC3);
    display_packed = cv::Mat::zeros(450, 800, CV_8UC3);
}

bool CameraTestController::initialize() {
    cv::namedWindow("Original Camera", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Packed Camera", cv::WINDOW_AUTOSIZE);
    
    // Position windows side by side
    cv::moveWindow("Original Camera", 100, 100);
    cv::moveWindow("Packed Camera", 950, 100);
    
    std::cout << "[CameraTest] Dual windows initialized" << std::endl;
    return true;
}

void CameraTestController::render_frame(const cv::Mat& original, const cv::Mat& packed) {
    // Show both original and packed for camera test
    if (!original.empty()) {
        cv::resize(original, display_original, cv::Size(800, 450));
        cv::imshow("Original Camera", display_original);
    }
    
    if (!packed.empty()) {
        cv::resize(packed, display_packed, cv::Size(800, 450));
        cv::imshow("Packed Camera", display_packed);
    }
}

bool CameraTestController::handle_events() {
    char key = cv::waitKey(1);
    return !(key == 'q' || key == 27);  // Continue unless quit
}

void CameraTestController::cleanup() {
    cv::destroyWindow("Original Camera");
    cv::destroyWindow("Packed Camera");
    std::cout << "[CameraTest] Windows closed" << std::endl;
}

// VideoTestController implementation (unchanged)
VideoTestController::VideoTestController() {
    display_original = cv::Mat::zeros(450, 800, CV_8UC3);
    display_packed = cv::Mat::zeros(450, 800, CV_8UC3);
}

bool VideoTestController::initialize() {
    cv::namedWindow("Original Video", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Packed Output", cv::WINDOW_AUTOSIZE);
    
    // Position windows side by side
    cv::moveWindow("Original Video", 100, 100);
    cv::moveWindow("Packed Output", 950, 100);
    
    std::cout << "[VideoTest] Dual windows initialized" << std::endl;
    return true;
}

void VideoTestController::render_frame(const cv::Mat& original, const cv::Mat& packed) {
    // Show both original and packed
    if (!original.empty()) {
        cv::resize(original, display_original, cv::Size(800, 450));
        cv::imshow("Original Video", display_original);
    }
    
    if (!packed.empty()) {
        cv::resize(packed, display_packed, cv::Size(800, 450));
        cv::imshow("Packed Output", display_packed);
    }
}

bool VideoTestController::handle_events() {
    char key = cv::waitKey(1);
    return !(key == 'q' || key == 27);  // Continue unless quit
}

void VideoTestController::cleanup() {
    cv::destroyWindow("Original Video");
    cv::destroyWindow("Packed Output");
    std::cout << "[VideoTest] Windows closed" << std::endl;
}