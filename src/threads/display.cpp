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
        cv::Mat revalidated = sharedData.getRevalidated();
        cv::Mat smoothedVis = sharedData.getSmoothedImportanceVisualization();
        
        if (packed.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        
        displayManager.showFrame("Original", original);
        displayManager.showFrame("Packed", packed);
        displayManager.showFrame("Importance", importance);
        displayManager.showFrame("Revalidated", revalidated);
        displayManager.showFrame("Smoothed Importance", smoothedVis);

        if (!displayManager.handleEvents()) {
            running.store(false);
            break;
        }
        
        framesRendered.fetch_add(1);
    }
}

double DisplayThread::getActualFps() const { return targetFps; }
double DisplayThread::getAvgFrameTime() const { return 1000.0 / targetFps; }