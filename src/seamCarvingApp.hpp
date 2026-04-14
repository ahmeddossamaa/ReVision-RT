#pragma once
#include "core/config.hpp"
#include "core/logger.hpp"
#include <memory>

class SeamCarvingApp {
private:
    Config& config;

public:
    SeamCarvingApp();
    ~SeamCarvingApp() = default;
    
    bool initialize();
    void run();

private:
    void setupLogging();
    void loadConfiguration();
};