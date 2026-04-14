#pragma once
#include "../core/data.hpp"
#include "../core/config.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

class ValidatorThread : public BaseThread {
private:
    SharedData& sharedData;

public:
    ValidatorThread(SharedData& data);
    ~ValidatorThread();

    void start() override;
private:
    void runLoop();
    void processQueue();
    void revalidateSeamChain(PixelCore* start);
};