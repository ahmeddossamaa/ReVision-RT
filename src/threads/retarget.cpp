#include "retarget.hpp"
#include "../algorithms/seamCarving.hpp"
#include "../utils/frameProcessor.hpp"

void RetargetThread::start() {
    if (running.load()) {
        Logger::warn("Thread already running", "Retarget");
        return;
    }
    
    running.store(true);
    workerThread = std::thread(&RetargetThread::runLoop, this);
    Logger::info("Started, target width: " + std::to_string(targetWidth.load()), "Retarget");
}

void RetargetThread::stop() {
    if (!running.load()) return;
    
    running.store(false);
    if (workerThread.joinable()) {
        workerThread.join();
    }
    Logger::info("Stopped after removing " + std::to_string(seamsRemoved.load()) + " seams", "Retarget");
}

void RetargetThread::runLoop() {
    while (running.load()) {
        int currentWidth = sharedData.getWidth();
        int target = targetWidth.load();
        
        // Logger::info("Reaching " + std::to_string(currentWidth) + " - " + std::to_string(target), "Retarget");
        if (currentWidth <= target) {
            // std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        
        removeSeam();
        // std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void RetargetThread::removeSeam() {
    auto pixelPtrsCopy = sharedData.getPixelPtrs();
    auto validityCopy = sharedData.getValidity();
    int width = sharedData.getWidth();
    int height = sharedData.getHeight();
    
    if (width <= 1 || height <= 1) {
        Logger::warn("Cannot remove seam, dimensions too small", "Retarget");
        return;
    }
    
    SeamCarving::calculateEnergyIncremental(pixelPtrsCopy, width, height);
    SeamCarving::invalidateSeam(pixelPtrsCopy, validityCopy, width, height);
    
    // sharedData.setWidth(width - 1);
    
    // FrameProcessor::rebuildMaps(validityCopy, sharedData.getPixels(), sharedData.getPixelPtrs(), 
    //                            width - 1, height, sharedData.getMapX(), sharedData.getMapY(), 
    //                            sharedData.getRowWidths());

    // sharedData.rebuildStructure(validityCopy, width - 1);
    
    {
        std::lock_guard<std::mutex> guard(sharedData.getStructureMutex());
        // sharedData.getValidity() = validityCopy;
        sharedData.rebuildStructure(validityCopy);
    }
    
    seamsRemoved.fetch_add(1);
    
    if (seamsRemoved.load() % 10 == 0) {
        Logger::debug("Removed " + std::to_string(seamsRemoved.load()) + " seams, width: " + 
                     std::to_string(width - 1), "Retarget");
    }
}