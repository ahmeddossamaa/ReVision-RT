#include "../src/utils/appRunner.hpp"
#include "../src/output/camera.controller.hpp"
#include "../src/utils/logger.hpp"

int main(int argc, char* argv[]) {
    try {
        Logger::setLevel(LogLevel::INFO);
        float widthRatio = 0.75f;
    
        if (argc >= 2) {
            widthRatio = std::stof(argv[1]);
            widthRatio = std::clamp(widthRatio, 0.1f, 1.0f);
        }
        
        Logger::info("Camera test with width ratio: " + std::to_string(widthRatio), "CameraTest");
        
        auto controller = std::make_unique<CameraTestController>();
        int result = AppRunner::run(std::move(controller), true, widthRatio);
        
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