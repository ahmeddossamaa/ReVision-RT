// src/threads/motion.hpp
#pragma once
#include "../core/data.hpp"
#include "../utils/config.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

class MotionThread : public BaseThread {
private:
    SharedData& sharedData;
    std::atomic<int> lastFrame{0};
    std::atomic<int> sobelCounter{0};
public:
    MotionThread(SharedData& data);
    ~MotionThread();

    void start() override;
private:
    void runLoop();
    bool hasNewFrame() const;
    void refreshSobel();
    void updateMotionMap();
    void processMotion();
};