#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>
#include <vector>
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
    void processBatch(const std::vector<PixelCore*>& batch);
    PixelCore* findSeamHead(PixelCore* pixel);
    void markSeamValid(PixelCore* head, std::vector<std::vector<bool>>& validity);
    void applyValidityChanges(const std::vector<std::vector<bool>>& validityCopy);
};