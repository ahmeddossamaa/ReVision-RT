#include "video.controller.hpp"
#include "../utils/logger.hpp"

// VideoTestController implementation
VideoTestController::VideoTestController() {
    displayOriginal = cv::Mat::zeros(450, 800, CV_8UC3);
    displayPacked = cv::Mat::zeros(450, 800, CV_8UC3);
}

bool VideoTestController::initialize() {
    cv::namedWindow("Original Video", cv::WINDOW_AUTOSIZE);
    cv::namedWindow("Packed Output", cv::WINDOW_AUTOSIZE);
    
    cv::moveWindow("Original Video", 100, 100);
    cv::moveWindow("Packed Output", 950, 100);
    
    Logger::info("Dual windows initialized", "VideoTest");
    return true;
}

void VideoTestController::renderFrame(const cv::Mat& original, const cv::Mat& packed) {
    if (original.empty()) {
        Logger::warn("Original frame is empty", "VideoTest");
        return;
    }
    
    if (packed.empty()) {
        Logger::warn("Packed frame is empty", "VideoTest");
        return;
    }
    
    if (original.cols > 800 || original.rows > 450) {
        cv::resize(original, displayOriginal, cv::Size(800, 450));
        cv::imshow("Original Video", displayOriginal);
    } else {
        cv::imshow("Original Video", original);
    }
    
    if (packed.cols > 800 || packed.rows > 450) {
        cv::resize(packed, displayPacked, cv::Size(800, 450));
        cv::imshow("Packed Output", displayPacked);
    } else {
        cv::imshow("Packed Output", packed);
    }
}

bool VideoTestController::handleEvents() {
    char key = cv::waitKey(1);
    if (key == 'q' || key == 27) {
        Logger::info("Quit key pressed", "VideoTest");
        return false;
    }
    return true;
}

void VideoTestController::cleanup() {
    cv::destroyWindow("Original Video");
    cv::destroyWindow("Packed Output");
    Logger::info("Windows closed", "VideoTest");
}