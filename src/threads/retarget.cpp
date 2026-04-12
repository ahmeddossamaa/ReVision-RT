#include "retarget.hpp"
#include "../algorithms/seamCarving.hpp"
#include "../utils/frameProcessor.hpp"

RetargetThread::RetargetThread(SharedData& data) : sharedData(data) {
    setTickRate(Config::get().frequencies.seam_carving_fps);
}

RetargetThread::~RetargetThread() {
    stop();
}

void RetargetThread::start() {
    if (running.load()) return;
    running.store(true);
    workerThread = std::thread(&RetargetThread::runLoop, this);
    Logger::info("Started, target width: " + std::to_string(targetWidth.load()), "Retarget");
}

void RetargetThread::runLoop() {
    lastTick = std::chrono::steady_clock::now();
    
    while (running.load()) {
        int currentWidth = sharedData.getWidth();
        int target = targetWidth.load();
        
        // Check state transition
        if (currentWidth <= target && state.load() == RetargetState::INITIAL_CARVING) {
            state.store(RetargetState::MAINTENANCE);
            Logger::info("Reached target, entering maintenance", "Retarget");
        }
        
        // Nothing to do?
        if (currentWidth <= target) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            continue;
        }
        
        // In maintenance but not time yet?
        if (state.load() == RetargetState::MAINTENANCE && !shouldTick()) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            continue;
        }
        
        // If we're here: we need to remove a seam
        removeSeam();
        
        // Yield in initial carving, sleep in maintenance
        if (state.load() == RetargetState::INITIAL_CARVING) {
            std::this_thread::yield();
        } else {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }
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
    SeamCarving::invalidateSeam(pixelPtrsCopy, validityCopy, sharedData.getRevalidated(), sharedData.getSpatialDensity(), sharedData.getSpatialPenalty(), width, height, targetWidth, sharedData.newSeamId());

    sharedData.rebuildStructure(validityCopy, width - 1);
    
    seamsRemoved.fetch_add(1);
    
    if (seamsRemoved.load() % 10 == 0) {
        Logger::debug("Removed " + std::to_string(seamsRemoved.load()) + " seams, width: " + 
                     std::to_string(width - 1), "Retarget");
    }
}