// src/threads/validator.hpp
#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>
#include <set>

class ValidatorThread {
private:
    SharedData& sharedData;
    std::thread workerThread;
    std::atomic<bool> running{false};

public:
    ValidatorThread(SharedData& data);
    ~ValidatorThread();
    
    void start();
    void stop();
    bool isRunning() const;

private:
    void runLoop();
    void processQueue();
    PixelCore* findSeamHead(PixelCore* pixel);
    void revalidateSeamChain(PixelCore* seamHead);
};