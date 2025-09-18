#include "frameProcessor.hpp"
#include "../core/data.hpp"
#include "../utils/logger.hpp"

cv::Mat FrameProcessor::scaleFrame(const cv::Mat& frame) {
    if (frame.empty()) return cv::Mat();
    if (frame.cols <= MAX_WIDTH && frame.rows <= MAX_HEIGHT) return frame;
    
    double scale = std::min((double)MAX_WIDTH / frame.cols, 
                           (double)MAX_HEIGHT / frame.rows);
    
    cv::Mat scaled;
    cv::resize(frame, scaled, cv::Size(
        static_cast<int>(frame.cols * scale),
        static_cast<int>(frame.rows * scale)
    ));
    return scaled;
}

void FrameProcessor::convertToGray(const cv::Mat& input, cv::Mat& gray) {
    if (input.empty()) return;
    cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
}

void FrameProcessor::buildCoordMaps(const cv::Size& size, cv::Mat& mapX, cv::Mat& mapY) {
    if (size.width <= 0 || size.height <= 0) return;
    
    for (int y = 0; y < size.height; ++y) {
        for (int x = 0; x < size.width; ++x) {
            mapX.at<float>(y, x) = x;
            mapY.at<float>(y, x) = y;
        }
    }
}

void FrameProcessor::remapFrame(const cv::Mat& input, const cv::Mat& mapX, const cv::Mat& mapY, cv::Mat& output) {
    if (input.empty() || mapX.empty() || mapY.empty()) return;
    cv::remap(input, output, mapX, mapY, cv::INTER_NEAREST);
}

void FrameProcessor::rebuildCoordMaps(
    const std::vector<std::vector<bool>>& validity, 

    int width, 
    int height, 

    cv::Mat& mapX, 
    cv::Mat& mapY, 

    std::vector<int>& rowWidths
) {
    if (validity.empty() || width <= 0 || height <= 0) return;
    
    for (int y = 0; y < height; ++y) {
        int outputCol = 0;
        
        // Fill valid coordinates
        for (int inputCol = 0; inputCol < width; ++inputCol) {
            if (!validity[inputCol][y]) continue;
            
            mapX.at<float>(y, outputCol) = inputCol;
            mapY.at<float>(y, outputCol) = y;
            outputCol++;
        }
        
        rowWidths[y] = outputCol;
        
        // Zero out the rest of the row
        for (int remainingCol = outputCol; remainingCol < width; ++remainingCol) {
            mapX.at<float>(y, remainingCol) = 0;
            mapY.at<float>(y, remainingCol) = 0;
        }
    }
    
    Logger::debug("Rebuilt coordinate maps for " + std::to_string(width) + "x" + std::to_string(height), "FrameProcessor");
}