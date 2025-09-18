#pragma once
#include "controllers.hpp"
#include <opencv2/opencv.hpp>
#include <memory>

class VideoTestController : public OutputController {
private:
    cv::Mat displayOriginal, displayPacked;
    
public:
    VideoTestController();
    bool initialize() override;
    void renderFrame(const cv::Mat& original, const cv::Mat& packed) override;
    bool handleEvents() override;
    void cleanup() override;
};