#include "displayManager.hpp"
#include "../utils/logger.hpp"

DisplayManager::DisplayManager() {}

DisplayManager::~DisplayManager() {
    cleanup();
}

bool DisplayManager::initialize() {
    addWindow("Original", 100, 100);
    addWindow("Packed", 950, 100);
    addWindow("Importance", 100, 600);
    addWindow("Revalidated", 950, 600);
    // addWindow("Smoothed Importance", 1800, 100);
    
    initialized = true;
    Logger::info("Display manager initialized with 3 windows", "DisplayManager");
    return true;
}

void DisplayManager::addWindow(const std::string& name, int x, int y) {
    cv::namedWindow(name, cv::WINDOW_AUTOSIZE);
    cv::moveWindow(name, x, y);
    windows[name] = cv::Mat();
    Logger::debug("Added window: " + name, "DisplayManager");
}

void DisplayManager::showFrame(const std::string& window, const cv::Mat& frame) {
    if (frame.empty()) return;
    cv::imshow(window, frame);
}

bool DisplayManager::handleEvents() {
    char key = cv::waitKey(1);
    if (key == 'q' || key == 27) {
        Logger::info("Quit key pressed", "DisplayManager");
        return false;
    }
    return true;
}

void DisplayManager::cleanup() {
    if (!initialized) return;
    
    for (const auto& window : windows) {
        cv::destroyWindow(window.first);
    }
    windows.clear();
    initialized = false;
    Logger::info("All windows closed", "DisplayManager");
}