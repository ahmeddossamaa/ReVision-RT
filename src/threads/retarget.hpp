#pragma once
#include "../core/data.hpp"
#include <thread>
#include <atomic>

class RetargetThread {
private:
    SharedData& shared_data;
    std::thread worker_thread;
    std::atomic<bool> running{false};
    int target_width = 1200;
    
public:
    RetargetThread(SharedData& data) : shared_data(data) {}
    ~RetargetThread() { stop(); }
    
    void start();
    void stop();
    void set_target_width(int width) { target_width = width; }
    
private:
    void run_loop();
    void remove_seam();
};