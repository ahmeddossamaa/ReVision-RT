// src/threads/validator.cpp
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
    if (workerThread.joinable()) {
        workerThread.join();
    }
    Logger::info("Validator thread stopped", "Validator");
}

bool ValidatorThread::isRunning() const {
    return running.load();
}

void ValidatorThread::runLoop() {
    while (running.load()) {
        if (sharedData.needsRevalidation()) {
            std::lock_guard<std::mutex> lock(sharedData.getSeamMutex());
            scanForRevalidation();
            sharedData.setNeedsRevalidation(false);
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
}

void ValidatorThread::scanForRevalidation() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& validity = sharedData.getValidity();
    auto& pixels = sharedData.getPixels();
    
    if (motionMap.empty()) return;
    
    int w = sharedData.getWidth();
    int h = sharedData.getHeight();
    
    std::set<PixelCore*> processedSeams;
    
    for (int x = 0; x < w && x < static_cast<int>(validity.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(validity[x].size()); ++y) {
            if (!validity[x][y] && motionMap.at<uchar>(y, x) > 30.0f) {
                PixelCore* seamHead = findSeamHead(&pixels[x][y]);
                if (seamHead && processedSeams.find(seamHead) == processedSeams.end()) {
                    revalidateSeamChain(seamHead);
                    processedSeams.insert(seamHead);
                }
            }
        }
    }
}

PixelCore* ValidatorThread::findSeamHead(PixelCore* pixel) {
    if (!pixel || !pixel->isValid()) return nullptr;
    
    PixelCore* head = pixel;
    while (head->seamUp) {
        head = head->seamUp;
    }
    return head;
}

void ValidatorThread::revalidateSeamChain(PixelCore* seamHead) {
    if (!seamHead) return;
    
    auto& validity = sharedData.getValidity();
    PixelCore* current = seamHead;
    int revalidatedPixels = 0;
    
    while (current) {
        if (current->isValid()) {
            validity[current->originalX][current->originalY] = true;
            revalidatedPixels++;
        }
        current = current->seamDown;
    }
    
    if (revalidatedPixels > 0) {
        int newWidth = sharedData.getWidth() + 1;
        sharedData.setWidth(newWidth);
        Logger::debug("Revalidated seam with " + std::to_string(revalidatedPixels) + " pixels", "Validator");
    }
}