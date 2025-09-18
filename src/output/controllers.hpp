#pragma once
#include <opencv2/opencv.hpp>
#include <memory>

class OutputController {
public:
    virtual ~OutputController() = default;
    virtual bool initialize() = 0;
    virtual void renderFrame(const cv::Mat& original, const cv::Mat& packed) = 0;
    virtual void cleanup() = 0;
    virtual bool handleEvents() = 0;
};