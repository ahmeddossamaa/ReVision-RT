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
    spatialPenalty.resize(w, 1.0f);
    
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            pixels[x][y].setPosition(x, y);
            pixelPtrs[x][y] = &pixels[x][y];
        }
    }
    
    mapX = cv::Mat::zeros(h, w, CV_32F);
    mapY = cv::Mat::zeros(h, w, CV_32F);
    input = cv::Mat::zeros(h, w, CV_8UC3);
    revalidated = cv::Mat::zeros(h, w, CV_8UC3);
    gray = cv::Mat::zeros(h, w, CV_8UC1);
    packed = cv::Mat::zeros(h, w, CV_8UC3);
    previousGray = cv::Mat::zeros(h, w, CV_8UC1);
    motionMap = cv::Mat::zeros(h, w, CV_8UC1);
    
    Logger::info("Allocated arrays for " + std::to_string(w) + "x" + std::to_string(h), "SharedData");
}

void SharedData::queuePixelForValidation(PixelCore* pixel) {
    {
        std::lock_guard<std::mutex> lock(validationQueueMutex);
        validationQueue.push(pixel);
    }
    validationCondition.notify_one();  // ← ADD THIS
}

PixelCore* SharedData::getNextPixelForValidation() {
    std::lock_guard<std::mutex> lock(validationQueueMutex);
    if (validationQueue.empty()) {
        hasValidationWork.store(false);  // Clear here
        return nullptr;
    }
    
    PixelCore* pixel = validationQueue.front();
    validationQueue.pop();
    return pixel;
}

bool SharedData::hasPixelsToValidate() const {
    return !validationQueue.empty();
}

void SharedData::clearValidationFlag() {
    hasValidationWork.store(false);
}

cv::Mat SharedData::getImportanceVisualization() const {
    if (pixels.empty()) return cv::Mat();
    
    int w = getWidth();
    int h = getHeight();
    cv::Mat importance(h, w, CV_8UC1);
    
    // float minVal = std::numeric_limits<float>::max();
    // float maxVal = std::numeric_limits<float>::lowest();
    
    // for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
    //     for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
    //         float val = pixels[x][y].importanceCurrent;
    //         minVal = std::min(minVal, val);
    //         maxVal = std::max(maxVal, val);
    //     }
    // }
    
    // float range = maxVal - minVal;
    // if (range > 0.001f) {
        for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
            for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
                // float normalized = (pixels[x][y].importanceCurrent - minVal) / range;
                // importance.at<uchar>(y, x) = static_cast<uchar>(normalized * 255.0f);
                importance.at<uchar>(y, x) = pixels[x][y].importanceCurrent * 255.0f;
            }
        }
    // }
    
    return importance;
}

int SharedData::recountWidth() const {
    int maxWidth = 0;
    int h = height.load();
    
    for (int y = 0; y < h && y < static_cast<int>(validity[0].size()); ++y) {
        int rowWidth = 0;
        for (int x = 0; x < static_cast<int>(validity.size()); ++x) {
            if (validity[x][y]) rowWidth++;
        }
        maxWidth = std::max(maxWidth, rowWidth);
    }
    
    return maxWidth;
}

void SharedData::rebuildStructure(
    const std::vector<std::vector<bool>>& newValidity,
    int newWidth
) {
    newWidth = std::min(newWidth, MAX_WIDTH);
    validity = newValidity;
    width.store(newWidth);
    
    int h = height.load();
    
    std::vector<std::vector<PixelCore*>> newPackedPixels(newWidth, std::vector<PixelCore*>(h, nullptr));
    std::vector<int> newRowWidths(h);
    cv::Mat newMapX = cv::Mat::zeros(h, newWidth, CV_32F);
    cv::Mat newMapY = cv::Mat::zeros(h, newWidth, CV_32F);
    
    for (int y = 0; y < h; ++y) {
        int outputCol = 0;
        for (int x = 0; x < static_cast<int>(newValidity.size()); ++x) {
            if (!newValidity[x][y]) continue;
            
            if (outputCol >= newWidth) {
                return;
            }
            
            newMapX.at<float>(y, outputCol) = static_cast<float>(x);
            newMapY.at<float>(y, outputCol) = static_cast<float>(y);
            newPackedPixels[outputCol][y] = &pixels[x][y];
            outputCol++;
        }
        newRowWidths[y] = outputCol;
    }
    
    mapX = std::move(newMapX);
    mapY = std::move(newMapY);
    rowWidths = std::move(newRowWidths);
    pixelPtrs = std::move(newPackedPixels);
}

cv::Mat SharedData::getSmoothedImportanceVisualization() const {
    if (pixels.empty()) return cv::Mat();
    
    int w = getWidth();
    int h = getHeight();
    cv::Mat vis(h, w, CV_8UC1);
    
    // Find min/max for normalization
    float minVal = std::numeric_limits<float>::max();
    float maxVal = std::numeric_limits<float>::lowest();
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float val = pixels[x][y].smoothedImportance;
            minVal = std::min(minVal, val);
            maxVal = std::max(maxVal, val);
        }
    }
    
    float range = maxVal - minVal;
    if (range < 0.001f) range = 1.0f;
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float normalized = (pixels[x][y].smoothedImportance - minVal) / range;
            vis.at<uchar>(y, x) = static_cast<uchar>(normalized * 255.0f);
        }
    }
    
    return vis;
}