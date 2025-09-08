#include <opencv2/opencv.hpp>
#include "../core/data.hpp"

cv::Mat scale_frame_if_needed(const cv::Mat& frame) {
    if (frame.cols <= MAX_WIDTH && frame.rows <= MAX_HEIGHT) {
        return frame;  // No scaling needed
    }
    
    double scale = std::min((double)MAX_WIDTH / frame.cols, 
                           (double)MAX_HEIGHT / frame.rows);
    
    int new_width = static_cast<int>(frame.cols * scale);
    int new_height = static_cast<int>(frame.rows * scale);
    
    cv::Mat scaled_frame;
    cv::resize(frame, scaled_frame, cv::Size(new_width, new_height));
    
    return scaled_frame;
};