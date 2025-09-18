#pragma once
#include "../core/data.hpp"
#include "../utils/logger.hpp"
#include <thread>
#include <atomic>

class RetargetThread {
private:
    SharedData& sharedData;
    std::thread workerThread;
    std::atomic<bool> running{false};
    std::atomic<int> targetWidth{400};
    
    // Performance tracking
    std::atomic<int> seamsRemoved{0};
    
public:
    RetargetThread(SharedData& data) : sharedData(data) {}
    ~RetargetThread() { stop(); }
    
    void start();
    void stop();
    bool isRunning() const { return running.load(); }
    void setTargetWidth(int width) { targetWidth.store(width); }
    int getTargetWidth() const { return targetWidth.load(); }
    int getSeamsRemoved() const { return seamsRemoved.load(); }
    
private:
    void runLoop();
    void removeSeam();
};