#include "seamCarvingApp.hpp"
#include "output/camera.controller.hpp"
#include "utils/appRunner.hpp"

SeamCarvingApp::SeamCarvingApp() : config(Config::get()) {
}

bool SeamCarvingApp::initialize() {
    setupLogging();
    loadConfiguration();
    
    Logger::info("Motion-Adaptive Seam Carving System", "SeamCarvingApp");
    Logger::info("Initialization complete", "SeamCarvingApp");
    
    return true;
}

void SeamCarvingApp::run() {
    auto controller = createController();
    
    Logger::info("Starting application with camera input", "SeamCarvingApp");
    Logger::info("Display target FPS: " + std::to_string(config.frequencies.display_fps), "SeamCarvingApp");
    Logger::info("Press 'q' or ESC in any window to quit", "SeamCarvingApp");
    
    // Let AppRunner handle all the heavy lifting
    int result = AppRunner::run(std::move(controller), true);
    
    if (result == 0) {
        Logger::info("Application closed successfully", "SeamCarvingApp");
    } else {
        Logger::error("Application failed with code: " + std::to_string(result), "SeamCarvingApp");
    }
}

void SeamCarvingApp::setupLogging() {
    // Set log level based on debug configuration
    if (config.debug.enable_logging) {
        if (config.debug.log_level == "DEBUG") {
            Logger::setLevel(LogLevel::DEBUG);
        } else if (config.debug.log_level == "WARN") {
            Logger::setLevel(LogLevel::WARN);
        } else if (config.debug.log_level == "ERROR") {
            Logger::setLevel(LogLevel::ERROR);
        } else {
            Logger::setLevel(LogLevel::INFO);
        }
    } else {
        Logger::setLevel(LogLevel::WARN); // Minimal logging if disabled
    }
    
    Logger::info("Logging initialized at level: " + config.debug.log_level, "SeamCarvingApp");
}

void SeamCarvingApp::loadConfiguration() {
    if (!config.load_from_file("config.ini")) {
        Logger::warn("Config file not found, using defaults", "SeamCarvingApp");
        Logger::info("You can create config.ini to customize settings", "SeamCarvingApp");
    } else {
        Logger::info("Configuration loaded from config.ini", "SeamCarvingApp");
    }
    
    // Log key configuration values
    Logger::debug("Display FPS: " + std::to_string(config.frequencies.display_fps), "SeamCarvingApp");
    Logger::debug("Optical Flow FPS: " + std::to_string(config.frequencies.optical_flow_fps), "SeamCarvingApp");
    Logger::debug("Seam Carving FPS: " + std::to_string(config.frequencies.seam_carving_fps), "SeamCarvingApp");
    Logger::debug("Thread Pool Size: " + std::to_string(config.performance.thread_pool_size), "SeamCarvingApp");
}

std::unique_ptr<OutputController> SeamCarvingApp::createController() {
    // Create appropriate controller based on configuration
    auto controller = std::make_unique<CameraTestController>();
    
    Logger::info("Created CameraTestController for dual-window display", "SeamCarvingApp");
    
    return controller;
}