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

public:
    MotionThread(SharedData& data);
    ~MotionThread();
    
    void start();
    void stop();
    bool isRunning() const;

private:
    void runLoop();
    bool hasNewFrame() const;
    void updateMotionMap();
    void processMotion();
};