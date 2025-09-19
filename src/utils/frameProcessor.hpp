#pragma once
#include <opencv2/opencv.hpp>
#include <vector>
#include "../core/pixelCore.hpp" 

class FrameProcessor {
public:
    static cv::Mat scaleFrame(const cv::Mat& frame);
    static void convertToGray(const cv::Mat& input, cv::Mat& gray);
    static void buildCoordMaps(const cv::Size& size, cv::Mat& mapX, cv::Mat& mapY);
    static void remapFrame(const cv::Mat& input, const cv::Mat& mapX, const cv::Mat& mapY, cv::Mat& output);
    static void rebuildCoordMaps(const std::vector<std::vector<bool>>& validity, int width, int height, cv::Mat& mapX, cv::Mat& mapY, std::vector<int>& rowWidths);
    static void rebuildMaps(const std::vector<std::vector<bool>>& validity, std::vector<std::vector<PixelCore>>& pixels, std::vector<std::vector<PixelCore*>>& packedPixels, int width, int height, cv::Mat& mapX, cv::Mat& mapY, std::vector<int>& rowWidths);
};