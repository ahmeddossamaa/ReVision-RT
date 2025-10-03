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
            Logger::info("Before locking", "Validator");
            std::lock_guard<std::mutex> seamLock(sharedData.getStructureMutex());
            Logger::info("After locking", "Validator");
            revalidateSeamChain(pixel);
            Logger::info("After revalidateSeamChain", "Validator");
        }
    }
}

void ValidatorThread::revalidateSeamChain(PixelCore* start) {
    if (!start || !start->isValid()) {
        Logger::warn("Invalid start pixel", "Validator");
        return;
    }
    
    auto validity = sharedData.getValidity();
    int currentWidth = sharedData.getWidth();  // Capture before modifying validity
    int revalidated = 0;
    
    // Walk up
    PixelCore* current = start;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidated++;
        current = current->seamUp;
    }
    
    // Walk down
    current = start->seamDown;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidated++;
        current = current->seamDown;
    }
    
    if (revalidated > 0) {
        Logger::info("Revalidating " + std::to_string(revalidated) + " pixels", "Validator");
        sharedData.rebuildStructure(validity, currentWidth + 1);
        Logger::info("Revalidated " + std::to_string(revalidated) + " pixels", "Validator");
    }
}