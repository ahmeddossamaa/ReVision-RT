// src/core/data.cpp
#include "data.hpp"
#include "../utils/frameProcessor.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "../utils/logger.hpp"

void SharedData::allocate(int w, int h) {
    if (w <= 0 || h <= 0) return;
    
    std::lock_guard<std::mutex> guard(dataLock);
    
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
    previousGray = cv::Mat::zeros(h, w, CV_8UC1);
    motionMap = cv::Mat::zeros(h, w, CV_8UC1);
    
    Logger::info("Allocated arrays for " + std::to_string(w) + "x" + std::to_string(h), "SharedData");
}

void SharedData::queuePixelForValidation(PixelCore* pixel) {
    if (!pixel) return;
    
    {
        std::lock_guard<std::mutex> lock(validationQueueMutex);
        validationQueue.push(pixel);
    }
    validationCondition.notify_one();
}

PixelCore* SharedData::getNextPixelForValidation() {
    std::lock_guard<std::mutex> lock(validationQueueMutex);
    if (validationQueue.empty()) return nullptr;
    
    PixelCore* pixel = validationQueue.front();
    validationQueue.pop();
    return pixel;
}

bool SharedData::hasPixelsToValidate() {
    std::lock_guard<std::mutex> lock(validationQueueMutex);
    return !validationQueue.empty();
}

cv::Mat SharedData::getImportanceVisualization() const {
    if (pixels.empty()) return cv::Mat();
    
    int w = getWidth();
    int h = getHeight();
    cv::Mat importance(h, w, CV_8UC1);
    
    float minVal = std::numeric_limits<float>::max();
    float maxVal = std::numeric_limits<float>::lowest();
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float val = pixels[x][y].importanceCurrent;
            minVal = std::min(minVal, val);
            maxVal = std::max(maxVal, val);
        }
    }
    
    float range = maxVal - minVal;
    if (range > 0.001f) {
        for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
            for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
                float normalized = (pixels[x][y].importanceCurrent - minVal) / range;
                importance.at<uchar>(y, x) = static_cast<uchar>(normalized * 255.0f);
            }
        }
    }
    
    return importance;
}