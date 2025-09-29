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
    sharedData.getValidationCondition().notify_all();
    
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
        std::unique_lock<std::mutex> lock(sharedData.getValidationQueueMutex());
        sharedData.getValidationCondition().wait(lock, [this] { 
            return sharedData.hasPixelsToValidate() || !running.load(); 
        });
        
        if (!running.load()) break;
        
        processQueue();
    }
}

void ValidatorThread::processQueue() {
    std::set<PixelCore*> processedSeams;
    
    while (PixelCore* pixel = sharedData.getNextPixelForValidation()) {
        if (!pixel || !pixel->isValid()) continue;
        
        if (!sharedData.getValidity()[pixel->originalX][pixel->originalY]) {
            PixelCore* seamHead = findSeamHead(pixel);
            
            if (seamHead && processedSeams.find(seamHead) == processedSeams.end()) {
                std::lock_guard<std::mutex> seamLock(sharedData.getSeamMutex());
                revalidateSeamChain(seamHead);
                processedSeams.insert(seamHead);
            }
        }
    }
}

PixelCore* ValidatorThread::findSeamHead(PixelCore* pixel) {
    if (!pixel) return nullptr;
    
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
        if (current->originalX >= 0 && current->originalY >= 0) {
            validity[current->originalX][current->originalY] = true;
            revalidatedPixels++;
        }
        current = current->seamDown;
    }
    
    if (revalidatedPixels > 0) {
        int newWidth = sharedData.getWidth() + 1;
        sharedData.setWidth(newWidth);
        Logger::debug("Revalidated seam: " + std::to_string(revalidatedPixels) + " pixels", "Validator");
    }
}