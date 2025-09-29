#include "display.hpp"

DisplayThread::DisplayThread(SharedData& data, OpenCV& cameraRef) 
    : sharedData(data), camera(cameraRef) {
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / targetFps));
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (running.load()) return;
    
    if (!displayManager.initialize()) {
        Logger::error("Failed to initialize display manager", "Display");
        return;
    }
    
    running.store(true);
    workerThread = std::thread(&DisplayThread::runLoop, this);
    Logger::info("Thread started at " + std::to_string(targetFps) + " FPS", "Display");
}

void DisplayThread::stop() {
    if (!running.load()) return;
    
    running.store(false);
    if (workerThread.joinable()) {
        workerThread.join();
    }
    displayManager.cleanup();
    Logger::info("Thread stopped", "Display");
}

void DisplayThread::setFps(double fps) {
    if (fps <= 0) return;
    
    targetFps = fps;
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / fps));
}

void DisplayThread::runLoop() {
    while (running.load()) {
        cv::Mat original = sharedData.getInput();
        cv::Mat packed = sharedData.getPacked();
        cv::Mat importance = sharedData.getImportanceVisualization();
        // cv::Mat motionDebug = sharedData.getMotionMap();
        std::vector<int>& rowWidths = sharedData.getRowWidths();

        int minWidth = *std::min_element(rowWidths.begin(), rowWidths.end());
        cv::Rect cropRect(0, 0, minWidth, packed.rows);
        cv::Mat croppedPacked = packed(cropRect);

        displayManager.showFrame("Original", original);
        displayManager.showFrame("Packed", croppedPacked);
        displayManager.showFrame("Importance", importance);
        // displayManager.showFrame("Motion", motionDebug);
        
        if (!displayManager.handleEvents()) {
            running.store(false);
            break;
        }
        
        framesRendered.fetch_add(1);
    }
}

double DisplayThread::getActualFps() const { return targetFps; }
double DisplayThread::getAvgFrameTime() const { return 1000.0 / targetFps; }