#include "seamCarvingApp.hpp"

int main(int argc, char* argv[]) {
    try {
        SeamCarvingApp app;
        
        if (!app.initialize()) {
            return 1;
        }
        
        app.run();
        return 0;
        
    } catch (const std::exception& e) {
        Logger::error("Fatal error: " + std::string(e.what()), "Main");
        return 1;
    }
}