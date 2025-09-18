#pragma once
#include "../output/controllers.hpp"
#include <memory>
#include <string>

class AppRunner {
public:
    static int run(
        std::unique_ptr<OutputController> controller, 
        bool isCamera = true, 
        const std::string& videoPath = ""
    );
};