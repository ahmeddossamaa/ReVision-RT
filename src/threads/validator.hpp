#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>

class ValidatorThread {
private:
    SharedData& sharedData;
    std::thread workerThread;
    std::atomic<bool> running{false};

    float importanceThreshold{0.0f};
    int lastThresholdUpdate{0};
public:
    ValidatorThread(SharedData& data);
    ~ValidatorThread();
    
    void start();
    void stop();
    bool isRunning() const;

private:
    void runLoop();
    void processQueue();
    void revalidateSeamChain(PixelCore* start);
    void applyGaussianPenalty(std::vector<float>& penalty, int center, float sigma);
    void updateImportanceThreshold();
};