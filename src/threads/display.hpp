#pragma once
#include "../core/data.hpp"
#include "../utils/opencv.hpp"
#include "../output/controllers.hpp"
#include "../utils/logger.hpp"
#include <thread>
#include <atomic>
#include <chrono>
#include <memory>
#include "../utils/timer.hpp"

class DisplayThread {
private:
    SharedData& sharedData;
    OpenCV& camera;
    std::thread workerThread;
    std::atomic<bool> running{false};
    
    std::unique_ptr<OutputController> outputController;
    
    double targetFps = 60.0;
    std::chrono::microseconds frameDuration;
    
    std::atomic<int> framesRendered{0};

public:
    DisplayThread(SharedData& data, OpenCV& cameraRef, std::unique_ptr<OutputController> controller);
    ~DisplayThread();
    
    void start();
    void stop();
    bool isRunning() const { return running.load(); }
    void setFps(double fps);
    
    int getFramesRendered() const { return framesRendered.load(); }
    double getActualFps() const;
    double getAvgFrameTime() const;

private:
    void runLoop();
};