#pragma once
#include <opencv2/opencv.hpp>
#include <memory>

class OutputController {
public:
    virtual ~OutputController() = default;
    virtual bool initialize() = 0;
    virtual void render_frame(const cv::Mat& original, const cv::Mat& packed) = 0;
    virtual void cleanup() = 0;
    virtual bool handle_events() = 0;
};

class CameraTestController : public OutputController {
private:
    cv::Mat display_original, display_packed;  // Now dual windows
    
public:
    CameraTestController();
    bool initialize() override;
    void render_frame(const cv::Mat& original, const cv::Mat& packed) override;
    bool handle_events() override;
    void cleanup() override;
};

class VideoTestController : public OutputController {
private:
    cv::Mat display_original, display_packed;
    
public:
    VideoTestController();
    bool initialize() override;
    void render_frame(const cv::Mat& original, const cv::Mat& packed) override;
    bool handle_events() override;
    void cleanup() override;
};