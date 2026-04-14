#pragma once
#include "../core/data.hpp"
#include "../utils/logger.hpp"
#include "../utils/config.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

enum class RetargetState {
    INITIAL_CARVING,
    MAINTENANCE
};

class RetargetThread : public BaseThread {
private:
    SharedData& sharedData;
    std::atomic<int> targetWidth{550};
    
    // Performance tracking
    std::atomic<int> seamsRemoved{0};
    std::atomic<RetargetState> state{RetargetState::INITIAL_CARVING};
public:
    RetargetThread(SharedData& data);
    ~RetargetThread();
    
    bool hasReachedTarget() const { return state.load() == RetargetState::MAINTENANCE; }
    void setTargetWidth(int width) { targetWidth.store(width); }
    int getTargetWidth() const { return targetWidth.load(); }
    int getSeamsRemoved() const { return seamsRemoved.load(); }
    
    void start() override;
private:
    void runLoop();
    void removeSeam();
};