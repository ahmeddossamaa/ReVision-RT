#pragma once
#include <string>

class AppRunner {
public:
    static int run(
        bool isCamera = true, 
        const float widthRatio = 0.75f,
        const std::string& videoPath = ""
    );
};