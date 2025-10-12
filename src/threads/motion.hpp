// src/threads/motion.hpp
#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>

class MotionThread {
private:
    SharedData& sharedData;
    std::thread workerThread;
    std::atomic<bool> running{false};
    std::atomic<int> lastFrame{0};
    std::atomic<int> sobelCounter{0};
    
    static constexpr float SMOOTH_LAMBDA = 0.95f;
public:
    MotionThread(SharedData& data);
    ~MotionThread();
    
    void start();
    void stop();
    bool isRunning() const;

private:
    void runLoop();
    bool hasNewFrame() const;
    void refreshSobel();
    void updateMotionMap();
    void processMotion();
};