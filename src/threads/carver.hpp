// carver.hpp
#pragma once
#include "../core/data.hpp"
#include "../utils/parameterManager.hpp"
#include "../utils/config.hpp"
#include "../utils/fpsTracker.hpp"
#include "base.hpp"
#include <thread>
#include <atomic>

enum class CarverState {
    INITIAL_CARVING,
    MAINTENANCE
};

class CarverThread : public BaseThread {
private:
    SharedData& sharedData;
    ParameterManager& params;
    FpsTracker fpsTracker;
    
    std::atomic<int> targetWidth{550};
    std::atomic<int> seamsRemoved{0};
    std::atomic<CarverState> state{CarverState::INITIAL_CARVING};

public:
    CarverThread(SharedData& data, ParameterManager& params);
    ~CarverThread();
    
    void start() override;
    void setTargetWidth(int width) { targetWidth.store(width); }
    int getTargetWidth() const { return targetWidth.load(); }
    int getSeamsRemoved() const { return seamsRemoved.load(); }
    CarverState getState() const { return state.load(); }
    bool hasReachedTarget() const { return state.load() == CarverState::MAINTENANCE; }

private:
    void runLoop();
    void removeSeam();
    void processValidationQueue();
    void revalidateAndRemove(PixelCore* start);
};