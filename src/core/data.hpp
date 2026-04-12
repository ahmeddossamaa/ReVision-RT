#pragma once
#include <vector>
#include <atomic>
#include <memory>
#include <iostream>
#include <mutex>
#include <thread>
#include <chrono>
#include <queue>
#include <unordered_set>
#include <condition_variable>
#include <opencv2/opencv.hpp>
#include "pixelCore.hpp"

constexpr int MAX_WIDTH = 800;
constexpr int MAX_HEIGHT = 450;

class SharedData {
private:
    cv::Mat input, gray, packed, revalidated;
    cv::Mat previousGray;
    cv::Mat motionMap;
    
    std::vector<std::vector<PixelCore>> pixels;
    std::vector<std::vector<PixelCore*>> pixelPtrs;
    std::vector<std::vector<bool>> validity;
    std::vector<float> spatialPenalty;
    std::vector<float> spatialDensity;
    
    cv::Mat mapX, mapY;
    std::vector<int> rowWidths;
    
    std::atomic<int> width{MAX_WIDTH}, height{MAX_HEIGHT};
    
    mutable std::mutex dataLock;              // Protects cv::Mats
    mutable std::mutex structureMutex;        // Protects validity + maps + pixelPtrs
    
    std::queue<PixelCore*> validationQueue;
    std::unordered_set<int> pendingSeamIds;      // seam IDs already in the queue
    mutable std::mutex validationQueueMutex;
    std::condition_variable validationCondition;

    std::atomic<int> nextSeamId{0};
    std::atomic<int> frameCounter{0};
    std::atomic<bool> validatorActive{false};
    std::atomic<bool> hasValidationWork{false};
public:
    void allocate(int w, int h);
    
    cv::Mat& getInput() { return input; }
    cv::Mat& getRevalidated() { return revalidated; }
    cv::Mat& getGray() { return gray; }
    cv::Mat& getPacked() { return packed; }
    cv::Mat& getPreviousGray() { return previousGray; }
    cv::Mat& getMotionMap() { return motionMap; }
    
    cv::Mat getInput() const { std::lock_guard<std::mutex> guard(dataLock); return input.clone(); }
    cv::Mat getGray() const { std::lock_guard<std::mutex> guard(dataLock); return gray.clone(); }
    cv::Mat getPacked() const { std::lock_guard<std::mutex> guard(dataLock); return packed.clone(); }
    
    auto& getPixels() { return pixels; }
    auto& getPixelPtrs() { return pixelPtrs; }
    auto& getValidity() { return validity; }
    const std::vector<float>& getSpatialPenalty() const { return spatialPenalty; }
    const std::vector<float>& getSpatialDensity() const { return spatialDensity; }
    
    const auto& getPixels() const { return pixels; }
    const auto& getPixelPtrs() const { return pixelPtrs; }
    const auto& getValidity() const { return validity; }
    
    cv::Mat& getMapX() { return mapX; }
    cv::Mat& getMapY() { return mapY; }
    std::vector<int>& getRowWidths() { return rowWidths; }
    std::vector<float>& getSpatialPenalty() { return spatialPenalty; }
    std::vector<float>& getSpatialDensity() { return spatialDensity; }
    
    int getWidth() const { return width.load(); }
    int getHeight() const { return height.load(); }
    void setWidth(int w) { width.store(w); }
    void setHeight(int h) { height.store(h); }
    
    int recountWidth() const;
    
    int getFrameCounter() const { return frameCounter.load(); }
    void incrementFrameCounter() { frameCounter.fetch_add(1); }
    
    std::mutex& getDataMutex() { return dataLock; }
    std::mutex& getStructureMutex() { return structureMutex; }
    
    void queuePixelForValidation(PixelCore* pixel);
    PixelCore* getNextPixelForValidation();
    int  newSeamId() { return nextSeamId.fetch_add(1); }
    bool hasPixelsToValidate() const;
    void clearValidationFlag();
    std::mutex& getValidationQueueMutex() { return validationQueueMutex; }
    std::condition_variable& getValidationCondition() { return validationCondition; }
    
    cv::Mat getImportanceVisualization() const;
    void rebuildStructure(const std::vector<std::vector<bool>>& newValidity, const int newWidth);
    void snapshotImportance();   // copies importanceCurrent → importanceSnapshot for all active pixelPtrs

    void setValidatorActive(bool active) { validatorActive.store(active); }
    bool isValidatorActive() const { return validatorActive.load(); }
};