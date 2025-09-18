#include "../src/utils/appRunner.hpp"
#include "../src/output/camera.controller.hpp"
#include "../src/utils/logger.hpp"

int main() {
    try {
        Logger::setLevel(LogLevel::INFO);
        Logger::info("Camera Test (Dual Windows + Seam Carving)", "CameraTest");
        
        auto controller = std::make_unique<CameraTestController>();
        int result = AppRunner::run(std::move(controller), true);
        
        if (result != 0) {
            Logger::error("Camera test failed", "CameraTest");
            return 1;
        }
        
        Logger::info("Camera test completed successfully", "CameraTest");
        return 0;
        
    } catch (const std::exception& e) {
        Logger::error("Test failed: " + std::string(e.what()), "CameraTest");
        return 1;
    }
}