// validator.cpp
#include "validator.hpp"
#include "../utils/logger.hpp"

ValidatorThread::ValidatorThread(SharedData& data) : sharedData(data) {}

ValidatorThread::~ValidatorThread() {
    stop();
}

void ValidatorThread::start() {
    if (running.load()) return;
    running.store(true);
    workerThread = std::thread(&ValidatorThread::runLoop, this);
    Logger::info("Validator thread started", "Validator");
}

void ValidatorThread::stop() {
    if (!running.load()) return;
    running.store(false);
    sharedData.getValidationCondition().notify_all();
    if (workerThread.joinable()) workerThread.join();
    Logger::info("Validator thread stopped", "Validator");
}

bool ValidatorThread::isRunning() const {
    return running.load();
}

void ValidatorThread::runLoop() {
    while (running.load()) {
        {
            std::unique_lock<std::mutex> lock(sharedData.getValidationQueueMutex());
            sharedData.getValidationCondition().wait(lock, [this] {
                return sharedData.hasPixelsToValidate() || !running.load();
            });
            
            if (!running.load()) break;
        }
        
        processQueue();
    }
}

void ValidatorThread::processQueue() {
    while (PixelCore* pixel = sharedData.getNextPixelForValidation()) {
        if (
            !pixel || 
            !pixel->isValid() || 
            sharedData.getValidity()[pixel->originalX][pixel->originalY]
        ) continue;
        
        {
            std::lock_guard<std::mutex> seamLock(sharedData.getStructureMutex());
            revalidateSeamChain(pixel);
        }
        std::this_thread::yield();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}

void ValidatorThread::applyGaussianPenalty(std::vector<float>& penalty, int center, float sigma) {
    int radius = static_cast<int>(3 * sigma);
    
    for (int i = std::max(0, center - radius); 
         i < std::min(static_cast<int>(penalty.size()), center + radius); 
         ++i) {
        float dist = static_cast<float>(i - center);
        float gaussian = exp(-(dist * dist) / (2 * sigma * sigma));
        penalty[i] += gaussian * 5.0f;  // Accumulate penalty
    }
}

void ValidatorThread::updateImportanceThreshold() {
    auto& pixels = sharedData.getPixels();
    int w = sharedData.getWidth();
    int h = sharedData.getHeight();
    
    std::vector<float> values;
    values.reserve(w * h);
    
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            values.push_back(pixels[x][y].smoothedImportance);
        }
    }
    
    size_t idx = values.size() * 0.3;
    std::nth_element(values.begin(), values.begin() + idx, values.end());
    importanceThreshold = values[idx];
    
    lastThresholdUpdate = sharedData.getFrameCounter();
}

void ValidatorThread::revalidateSeamChain(PixelCore* start) {
    if (!start || !start->isValid()) return;
    
    // Update threshold every 30 frames
    if (sharedData.getFrameCounter() - lastThresholdUpdate > 30) {
        updateImportanceThreshold();
    }
    
    // Filter check
    if (start->smoothedImportance < importanceThreshold) {
        return;
    }
    
    // Apply spatial penalty
    auto& spatialPenalty = sharedData.getSpatialPenalty();
    int origX = start->originalX;
    if (origX >= 0 && origX < spatialPenalty.size()) {
        applyGaussianPenalty(spatialPenalty, origX, 10.0f);
    }

    auto validity = sharedData.getValidity();
    cv::Mat& revalidatedMap = sharedData.getRevalidated();
    int currentWidth = sharedData.getWidth();
    int revalidated = 0;
    
    // Walk up
    PixelCore* current = start;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidatedMap.at<cv::Vec3b>(current->originalY, current->originalX) = cv::Vec3b(255, 0, 0);
        revalidated++;
        current = current->seamUp;
    }
    
    // Walk down
    current = start->seamDown;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidatedMap.at<cv::Vec3b>(current->originalY, current->originalX) = cv::Vec3b(255, 0, 0);
        revalidated++;
        current = current->seamDown;
    }
    
    if (revalidated > 0) {
        sharedData.rebuildStructure(validity, currentWidth + 1);
    }
}