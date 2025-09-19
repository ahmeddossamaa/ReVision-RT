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
    
    cv::Mat newMapX = mapX.clone();
    cv::Mat newMapY = mapY.clone();
    std::vector<int> newRowWidths = rowWidths;
    
    newMapX.setTo(-1);
    newMapY.setTo(-1);
    
    for (int y = 0; y < height; ++y) {
        int outputCol = 0;
        
        for (int inputCol = 0; inputCol < static_cast<int>(validity.size()) && inputCol < width; ++inputCol) {
            if (!validity[inputCol][y]) continue;
            
            if (outputCol < width) {
                newMapX.at<float>(y, outputCol) = static_cast<float>(inputCol);
                newMapY.at<float>(y, outputCol) = static_cast<float>(y);
                outputCol++;
            }
        }
        
        newRowWidths[y] = outputCol;
    }
    
    mapX = newMapX;
    mapY = newMapY;
    rowWidths = newRowWidths;
    
    Logger::debug("Rebuilt coordinate maps for " + std::to_string(width) + "x" + std::to_string(height), "FrameProcessor");
}

void FrameProcessor::rebuildMaps(
    const std::vector<std::vector<bool>>& validity,
    std::vector<std::vector<PixelCore>>& pixels,
    std::vector<std::vector<PixelCore*>>& packedPixels,
    int width, int height, 
    cv::Mat& mapX, cv::Mat& mapY, 
    std::vector<int>& rowWidths) {
    
    if (validity.empty() || width <= 0 || height <= 0) return;
    
    cv::Mat newMapX = mapX.clone();
    cv::Mat newMapY = mapY.clone();
    std::vector<int> newRowWidths = rowWidths;
    std::vector<std::vector<PixelCore*>> newPackedPixels(width, std::vector<PixelCore*>(height, nullptr));
    
    newMapX.setTo(-1);
    newMapY.setTo(-1);
    
    for (int y = 0; y < height; ++y) {
        int outputCol = 0;
        
        for (int inputCol = 0; inputCol < static_cast<int>(validity.size()) && inputCol < static_cast<int>(pixels.size()); ++inputCol) {
            if (!validity[inputCol][y]) continue;
            
            if (outputCol < width) {
                newMapX.at<float>(y, outputCol) = static_cast<float>(inputCol);
                newMapY.at<float>(y, outputCol) = static_cast<float>(y);
                newPackedPixels[outputCol][y] = &pixels[inputCol][y];
                outputCol++;
            }
        }
        
        newRowWidths[y] = outputCol;
    }
    
    mapX = newMapX;
    mapY = newMapY;
    rowWidths = newRowWidths;
    packedPixels = newPackedPixels;
    
    Logger::debug("Rebuilt maps for " + std::to_string(width) + "x" + std::to_string(height), "FrameProcessor");
}