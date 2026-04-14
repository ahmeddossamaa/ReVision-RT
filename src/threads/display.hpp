#pragma once
#include "../core/data.hpp"
#include "../io/opencv.hpp"
#include "../io/displayManager.hpp"
#include "../core/logger.hpp"
#include "../core/config.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>
#include <chrono>
#include <memory>

class DisplayThread : public BaseThread {
private:
    SharedData& sharedData;
    OpenCV& camera;
    
    DisplayManager displayManager;
    
    double targetFps = 60.0;
    std::chrono::microseconds frameDuration;
    std::atomic<int> framesRendered{0};

public:
    DisplayThread(SharedData& data, OpenCV& cameraRef);
    ~DisplayThread();
    
    void setFps(double fps);
    
    int getFramesRendered() const { return framesRendered.load(); }
    double getActualFps() const;
    double getAvgFrameTime() const;

    void start() override;
private:
    void runLoop();
};