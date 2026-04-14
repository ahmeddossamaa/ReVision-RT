#pragma once
#include <string>
#include <iostream>
#include <sstream>

enum class LogLevel {
    DEBUG = 0,
    INFO = 1,
    WARN = 2,
    ERROR = 3
};

class Logger {
private:
    static LogLevel currentLevel;
    static std::string getLevelString(LogLevel level);
    static std::string getTimestamp();

public:
    static void setLevel(LogLevel level) { currentLevel = level; }
    static LogLevel getLevel() { return currentLevel; }
    
    static void debug(const std::string& message, const std::string& component = "");
    static void info(const std::string& message, const std::string& component = "");
    static void warn(const std::string& message, const std::string& component = "");
    static void error(const std::string& message, const std::string& component = "");
    
    // Template for easy formatting
    template<typename... Args>
    static void debug(const std::string& component, const std::string& format, Args... args) {
        if (currentLevel > LogLevel::DEBUG) return;
        std::stringstream ss;
        ((ss << args << " "), ...);
        debug(format + ss.str(), component);
    }
    
    template<typename... Args>
    static void info(const std::string& component, const std::string& format, Args... args) {
        if (currentLevel > LogLevel::INFO) return;
        std::stringstream ss;
        ((ss << args << " "), ...);
        info(format + ss.str(), component);
    }
    
    template<typename... Args>
    static void warn(const std::string& component, const std::string& format, Args... args) {
        if (currentLevel > LogLevel::WARN) return;
        std::stringstream ss;
        ((ss << args << " "), ...);
        warn(format + ss.str(), component);
    }
    
    template<typename... Args>
    static void error(const std::string& component, const std::string& format, Args... args) {
        std::stringstream ss;
        ((ss << args << " "), ...);
        error(format + ss.str(), component);
    }
};