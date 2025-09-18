#include "data.hpp"
#include "../utils/frameProcessor.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "../utils/logger.hpp"

void SharedData::allocate(int w, int h) {
    if (w <= 0 || h <= 0) return;
    
    std::lock_guard<std::mutex> guard(lock);
    
    width.store(w);
    height.store(h);
    
    pixels.resize(w, std::vector<PixelCore>(h));
    pixelPtrs.resize(w, std::vector<PixelCore*>(h));
    validity.resize(w, std::vector<bool>(h, true));
    rowWidths.resize(h, w);
    
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            pixels[x][y].setPosition(x, y);
            pixelPtrs[x][y] = &pixels[x][y];
        }
    }
    
    mapX = cv::Mat::zeros(h, w, CV_32F);
    mapY = cv::Mat::zeros(h, w, CV_32F);
    input = cv::Mat::zeros(h, w, CV_8UC3);
    gray = cv::Mat::zeros(h, w, CV_8UC1);
    packed = cv::Mat::zeros(h, w, CV_8UC3);
    
    Logger::info("Allocated arrays for " + std::to_string(w) + "x" + std::to_string(h), "SharedData");
}