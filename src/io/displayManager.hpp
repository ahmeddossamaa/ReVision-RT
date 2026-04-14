#pragma once
#include <opencv2/opencv.hpp>
#include <string>
#include <map>

class DisplayManager {
private:
    std::map<std::string, cv::Mat> windows;
    bool initialized = false;
    
public:
    DisplayManager();
    ~DisplayManager();
    
    bool initialize();
    void addWindow(const std::string& name, int x = 100, int y = 100);
    void showFrame(const std::string& window, const cv::Mat& frame);
    bool handleEvents();
    void cleanup();
};