#pragma once
#include "utils/config.hpp"
#include "utils/logger.hpp"
#include "output/controllers.hpp"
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
    std::unique_ptr<OutputController> createController();
};