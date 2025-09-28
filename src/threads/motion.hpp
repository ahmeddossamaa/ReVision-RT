// src/threads/motion.hpp
#pragma once
#include "../core/data.hpp"
#include "../utils/logger.hpp"
#include <thread>
#include <atomic>
#include <chrono>

class MotionThread {
private:
    SharedData& sharedData;
    std::thread workerThread;
    std::atomic<bool> running{false};
    
    std::atomic<int> lastProcessedFrame{0};

public:
    MotionThread(SharedData& data);
    ~MotionThread();
    
    void start();
    void stop();
    bool isRunning() const { return running.load(); }
    
private:
    void runLoop();
    bool hasNewFrame() const;
    
    // Motion processing methods
    void updateMotionMap();
    void updateEnergyFromMotion();
    
    // Future revalidation scanning
    void scanForRevalidation();
};