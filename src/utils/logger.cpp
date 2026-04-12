#include "logger.hpp"
#include <chrono>
#include <iomanip>

LogLevel Logger::currentLevel = LogLevel::DEBUG;

std::string Logger::getLevelString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO:  return "INFO ";
        case LogLevel::WARN:  return "WARN ";
        case LogLevel::ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

std::string Logger::getTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%H:%M:%S");
    return ss.str();
}

void Logger::debug(const std::string& message, const std::string& component) {
    if (currentLevel > LogLevel::DEBUG) return;
    
    std::cout << "[" << getTimestamp() << "] [" << getLevelString(LogLevel::DEBUG) << "]";
    if (!component.empty()) std::cout << " [" << component << "]";
    std::cout << " " << message << std::endl;
}

void Logger::info(const std::string& message, const std::string& component) {
    if (currentLevel > LogLevel::INFO) return;
    
    std::cout << "[" << getTimestamp() << "] [" << getLevelString(LogLevel::INFO) << "]";
    if (!component.empty()) std::cout << " [" << component << "]";
    std::cout << " " << message << std::endl;
}

void Logger::warn(const std::string& message, const std::string& component) {
    if (currentLevel > LogLevel::WARN) return;
    
    std::cout << "[" << getTimestamp() << "] [" << getLevelString(LogLevel::WARN) << "]";
    if (!component.empty()) std::cout << " [" << component << "]";
    std::cout << " " << message << std::endl;
}

void Logger::error(const std::string& message, const std::string& component) {
    std::cerr << "[" << getTimestamp() << "] [" << getLevelString(LogLevel::ERROR) << "]";
    if (!component.empty()) std::cerr << " [" << component << "]";
    std::cerr << " " << message << std::endl;
}