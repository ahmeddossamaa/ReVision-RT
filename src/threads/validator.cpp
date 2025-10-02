#include "validator.hpp"
#include "../utils/frameProcessor.hpp"
#include "../utils/logger.hpp"
#include <set>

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
        if (!sharedData.hasPixelsToValidate()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        
        std::vector<PixelCore*> batch;
        while (sharedData.hasPixelsToValidate()) {
            PixelCore* pixel = sharedData.getNextPixelForValidation();
            if (pixel) batch.push_back(pixel);
        }
        
        sharedData.clearValidationFlag();
        
        if (!batch.empty()) {
            processBatch(batch);
        }
    }
}

void ValidatorThread::processBatch(const std::vector<PixelCore*>& batch) {
    auto validityCopy = sharedData.getValidity();
    std::set<PixelCore*> processedHeads;
    bool anyChanges = false;
    
    for (PixelCore* pixel : batch) {
        if (!pixel) continue;
        // Logger::info("Processing pixel at (" + std::to_string(pixel->originalX) + "," + std::to_string(pixel->originalY) + ")", "Validator");
        
        if (!pixel || !pixel->isValid()) continue;
        if (validityCopy[pixel->originalX][pixel->originalY]) continue;
        
        PixelCore* head = findSeamHead(pixel);
        if (!head || processedHeads.count(head)) continue;
        
        markSeamValid(head, validityCopy);
        processedHeads.insert(head);
        anyChanges = true;
    }
    
    if (!anyChanges) return;
    
    applyValidityChanges(validityCopy);
    
    Logger::debug("Restored " + std::to_string(processedHeads.size()) + " seams", "Validator");
}

PixelCore* ValidatorThread::findSeamHead(PixelCore* pixel) {
    if (!pixel) return nullptr;
    
    PixelCore* head = pixel;
    while (head->seamUp) {
        head = head->seamUp;
    }
    return head;
}

void ValidatorThread::markSeamValid(PixelCore* head, std::vector<std::vector<bool>>& validity) {
    PixelCore* current = head;
    
    while (current) {
        int x = current->originalX;
        int y = current->originalY;
        
        if (x >= 0 && y >= 0 && x < static_cast<int>(validity.size()) && y < static_cast<int>(validity[0].size())) {
            validity[x][y] = true;
        }
        
        current = current->seamDown;
    }
}

void ValidatorThread::applyValidityChanges(const std::vector<std::vector<bool>>& validityCopy) {
    std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());

    sharedData.rebuildStructure(validityCopy);
    
    // sharedData.getValidity() = validityCopy;
    
    // int newWidth = sharedData.recountWidth();
    // int height = sharedData.getHeight();
    // sharedData.setWidth(newWidth);
    
    // FrameProcessor::rebuildMaps(
    //     sharedData.getValidity(),
    //     sharedData.getPixels(),
    //     sharedData.getPixelPtrs(),
    //     newWidth,
    //     height,
    //     sharedData.getMapX(),
    //     sharedData.getMapY(),
    //     sharedData.getRowWidths()
    // );
}