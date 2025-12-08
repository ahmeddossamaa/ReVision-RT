#pragma once
#include <thread>
#include <atomic>
#include <chrono>

class BaseThread {
protected:
    std::thread workerThread;
    std::atomic<bool> running{false};
    std::chrono::microseconds tickDuration;
    std::chrono::steady_clock::time_point lastTick;
    
    bool shouldTick() { return true; }
    void setTickRate(double fps) {}
    
    virtual void runLoop() = 0;  // ← ADD THIS

public:
    virtual ~BaseThread() = default;
    
    virtual void start() = 0;  // Must implement
    
    virtual void stop() {      // Can inherit
        if (!running.load()) return;
        running.store(false);
        if (workerThread.joinable()) {
            workerThread.join();
        }
    }
    
    bool isRunning() const { return running.load(); }
};