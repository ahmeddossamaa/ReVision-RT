// carver.cpp
#include "carver.hpp"
#include "../algorithms/seamCarving.hpp"
#include "../utils/logger.hpp"

CarverThread::CarverThread(SharedData& data, ParameterManager& params) 
    : sharedData(data)
    , params(params)
    , fpsTracker(10.0f, 0.9f) {
    setTickRate(Config::get().frequencies.seam_carving_fps);
}

CarverThread::~CarverThread() {
    stop();
}

void CarverThread::start() {
    if (running.load()) return;
    running.store(true);
    workerThread = std::thread(&CarverThread::runLoop, this);
    Logger::info("Started, target width: " + std::to_string(targetWidth.load()), "Carver");
}

void CarverThread::runLoop() {
    lastTick = std::chrono::steady_clock::now();
    
    while (running.load()) {
        int currentWidth = sharedData.getWidth();
        int target = targetWidth.load();
        
        if (currentWidth <= target && state.load() == CarverState::INITIAL_CARVING) {
            state.store(CarverState::MAINTENANCE);
            Logger::info("Reached target width, entering maintenance mode", "Carver");
        }
        
        if (state.load() == CarverState::INITIAL_CARVING) {
            if (currentWidth > target) {
                removeSeam();
                
                fpsTracker.tick();
                params.reportRetargetFps(fpsTracker.getFps());
                
                std::this_thread::yield();
            } else {
                std::this_thread::sleep_for(std::chrono::microseconds(100));
            }
            continue;
        }
        
        if (!shouldTick()) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
            continue;
        }
        
        processValidationQueue();
        
        fpsTracker.tick();
        params.reportRetargetFps(fpsTracker.getFps());
        
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
}

void CarverThread::removeSeam() {
    std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
    sharedData.snapshotImportance();

    auto& pixelPtrs = sharedData.getPixelPtrs();
    auto& validity = sharedData.getValidity();
    int width = sharedData.getWidth();
    int height = sharedData.getHeight();
    
    if (width <= 1 || height <= 1) {
        Logger::warn("Cannot remove seam, dimensions too small", "Carver");
        return;
    }
    
    int target = targetWidth.load();
    if (width <= target) return;
    
    int seamId = sharedData.newSeamId();
    SeamCarving::calculateEnergy(pixelPtrs, width, height);
    SeamCarving::invalidateSeam(
        pixelPtrs,
        validity,
        sharedData.getRevalidated(),
        sharedData.getSpatialDensity(),
        sharedData.getSpatialPenalty(),
        width,
        height,
        target,
        seamId
    );
    
    sharedData.rebuildStructure(validity, width - 1);
    
    seamsRemoved.fetch_add(1);
    
    if (seamsRemoved.load() % 10 == 0) {
        Logger::debug("Removed " + std::to_string(seamsRemoved.load()) + " seams, width: " + 
                     std::to_string(width - 1), "Carver");
    }
}

void CarverThread::processValidationQueue() {
    int processed = 0;
    int maxIterations = 5;
    
    for (int i = 0; i < maxIterations; ++i) {
        PixelCore* pixel = sharedData.getNextPixelForValidation();
        if (!pixel) break;
        
        revalidateAndRemove(pixel);
        processed++;
    }
}

void CarverThread::revalidateAndRemove(PixelCore* start) {
    if (!start) {
        Logger::warn("Null start pixel for revalidation", "Carver");
        return;
    }
    
    std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
    sharedData.snapshotImportance();

    auto& pixels = sharedData.getPixels();
    auto validity = sharedData.getValidity();
    cv::Mat& revalidatedMap = sharedData.getRevalidated();
    int width = sharedData.getWidth();
    int height = sharedData.getHeight();
    
    if (validity[start->originalX][start->originalY]) {
        // Logger::warn("Pixel already valid, skipping", "Carver");
        return;
    }
    
    int revalidated = 0;
    
    PixelCore* current = start;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidatedMap.at<cv::Vec3b>(current->originalY, current->originalX) = cv::Vec3b(255, 0, 0);
        current->seamId = -1;
        revalidated++;
        current = current->seamUp;
    }

    current = start->seamDown;
    while (current) {
        validity[current->originalX][current->originalY] = true;
        revalidatedMap.at<cv::Vec3b>(current->originalY, current->originalX) = cv::Vec3b(255, 0, 0);
        current->seamId = -1;
        revalidated++;
        current = current->seamDown;
    }
    
    if (revalidated == 0) return;
    
    int newWidth = width + 1;
    
    std::vector<std::vector<PixelCore*>> tempPixelPtrs(newWidth, std::vector<PixelCore*>(height, nullptr));
    
    for (int y = 0; y < height; ++y) {
        int col = 0;
        for (int x = 0; x < static_cast<int>(validity.size()) && col < newWidth; ++x) {
            if (validity[x][y]) {
                tempPixelPtrs[col][y] = &pixels[x][y];
                col++;
            }
        }
    }
    
    int newSeamId = sharedData.newSeamId();
    SeamCarving::invalidateSeam(
        tempPixelPtrs,
        validity,
        sharedData.getRevalidated(),
        sharedData.getSpatialDensity(),
        sharedData.getSpatialPenalty(),
        newWidth,
        height,
        width,
        newSeamId
    );
    
    sharedData.rebuildStructure(validity, width);
    
    Logger::debug("Revalidated " + std::to_string(revalidated) + " pixels, swapped seam, width: " + 
                 std::to_string(width), "Carver");
}