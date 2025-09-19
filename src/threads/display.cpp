#include "display.hpp"

DisplayThread::DisplayThread(
    SharedData& data, 
    OpenCV& cameraRef, 
    std::unique_ptr<OutputController> controller
): sharedData(data), camera(cameraRef), outputController(std::move(controller)) {
    
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / targetFps));
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (running.load()) return;
    
    if (!outputController->initialize()) {
        Logger::error("Failed to initialize output controller", "Display");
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
    outputController->cleanup();
    Logger::info("Thread stopped", "Display");
}

void DisplayThread::setFps(double fps) {
    if (fps <= 0) return;
    
    targetFps = fps;
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / fps));
    Logger::debug("FPS set to " + std::to_string(fps), "Display");
}

void DisplayThread::runLoop() {
    while (running.load()) {
        {
            cv::Mat& original = sharedData.getInput();
            cv::Mat& packed = sharedData.getPacked();
            std::vector<int>& rowWidths = sharedData.getRowWidths();

            int minWidth = *std::min_element(rowWidths.begin(), rowWidths.end());
            
            // Crop to show only valid pixels
            cv::Rect cropRect(0, 0, minWidth, packed.rows);
            cv::Mat croppedPacked = packed(cropRect);

            // Logger::info("Packed frame size: " + std::to_string(packed.cols) + "x" + std::to_string(packed.rows), "Display");
            
            if (!original.empty() && !packed.empty()) {
                outputController->renderFrame(original, croppedPacked);
            }
            
            if (!outputController->handleEvents()) {
                running.store(false);
                break;
            }
            
            framesRendered.fetch_add(1);
        }
    }
}

double DisplayThread::getActualFps() const {
    return targetFps;
}

double DisplayThread::getAvgFrameTime() const {
    return 1000.0 / targetFps;
}