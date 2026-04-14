#pragma once
#include "logger.hpp"
#include <chrono>
#include <string>

class Timer {
private:
    std::string functionName;
    std::string component;
    std::chrono::steady_clock::time_point startTime;
    
public:
    Timer(const std::string& name, const std::string& comp = "Timer") 
        : functionName(name), component(comp) {
        startTime = std::chrono::steady_clock::now();
    }
    
    ~Timer() {
        auto endTime = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime).count();
        
        if (duration > 1) {  // Only log if > 1ms
            Logger::debug(functionName + " took " + std::to_string(duration) + "ms", component);
        }
    }
};

// Convenience macros
#define TIME_FUNCTION() Timer timer(__FUNCTION__)
#define TIME_FUNCTION_COMP(component) Timer timer(__FUNCTION__, component)
#define TIME_BLOCK(name) Timer timer(name)
#define TIME_BLOCK_COMP(name, component) Timer timer(name, component)