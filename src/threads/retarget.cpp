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
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }
        
        removeSeam();
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
}

void RetargetThread::removeSeam() {
    // Step 1: Get current data (quick copies with lock)
    auto pixelPtrsCopy = sharedData.getPixelPtrs();
    auto validityCopy = sharedData.getValidity();
    int width = sharedData.getWidth();
    int height = sharedData.getHeight();
    
    if (width <= 1 || height <= 1) {
        Logger::warn("Cannot remove seam, dimensions too small", "Retarget");
        return;
    }

    // for (int x = 0; x < width && x < pixelPtrsCopy.size(); ++x) {
    //     for (int y = 0; y < height && y < pixelPtrsCopy[x].size(); ++y) {
    //         if (pixelPtrsCopy[x][y]) {
    //             pixelPtrsCopy[x][y]->energy = 0.5f;  // Force some energy
    //             pixelPtrsCopy[x][y]->importanceBase = 0.5f;  // Force some energy
    //             pixelPtrsCopy[x][y]->importanceCurrent = 0.5f;  // Force some energy
    //         }
    //     }
    // }

    // Logger::info("Forced energy to 0.5 for all pixels", "Retarget");
    
    // Step 2: Do expensive work on copies (no mutex held)
    SeamCarving::calculateEnergyIncremental(pixelPtrsCopy, width, height);
    SeamCarving::invalidateSeam(pixelPtrsCopy, validityCopy, width, height);
    
    // Step 3: Update shared data
    sharedData.setWidth(width - 1);
    
    // Rebuild coordinate maps with new validity
    FrameProcessor::rebuildCoordMaps(validityCopy, width - 1, height, sharedData.getMapX(), sharedData.getMapY(), sharedData.getRowWidths());

    // After rebuildCoordMaps in retarget thread
    Logger::debug("Row 0 width: " + std::to_string(sharedData.getRowWidths()[0]) + 
                ", mapX[0][0]: " + std::to_string(sharedData.getMapX().at<float>(0,0)) +
                ", mapX[0][500]: " + std::to_string(sharedData.getMapX().at<float>(0,500)), "Retarget");
    
    // Update validity in shared data
    {
        std::lock_guard<std::mutex> guard(sharedData.getMutex());
        // Logger::warn("In mutex", "Retarget");
        sharedData.getValidity() = validityCopy;
    }
    
    seamsRemoved.fetch_add(1);
    
    if (seamsRemoved.load() % 10 == 0) {
        Logger::debug("Removed " + std::to_string(seamsRemoved.load()) + " seams, width: " + 
                     std::to_string(width - 1), "Retarget");
    }
}