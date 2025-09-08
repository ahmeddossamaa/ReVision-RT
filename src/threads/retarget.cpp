#include "retarget.hpp"
#include "../algorithms/seam_carving.hpp"
#include <iostream>

void RetargetThread::start() {
    if (!running.load()) {
        running.store(true);
        worker_thread = std::thread(&RetargetThread::run_loop, this);
        std::cout << "[Retarget] Started, target width: " << target_width << std::endl;
    }
}

void RetargetThread::stop() {
    if (running.load()) {
        running.store(false);
        if (worker_thread.joinable()) {
            worker_thread.join();
        }
        std::cout << "[Retarget] Stopped" << std::endl;
    }
}

void RetargetThread::run_loop() {
    while (running.load()) {
        int current_width = shared_data.get_current_width();
        if (current_width <= target_width) {
            continue;
        }
        
        remove_seam();

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
}

void RetargetThread::remove_seam() {
    auto& packed_pixel_ptrs = const_cast<std::vector<std::vector<PixelCore*>>&>(
        shared_data.get_packed_pixel_ptrs()
    );
    auto& validity = const_cast<std::vector<std::vector<bool>>&>(
        shared_data.get_pixel_validity()
    );
    
    int width = shared_data.get_current_width();
    int height = shared_data.get_current_height();
    
    if (width <= 1 || packed_pixel_ptrs.empty()) return;
    
    // Use incremental energy calculation (christmas tree approach)
    SeamCarving::calculate_energy_incremental(packed_pixel_ptrs, width, height);
    
    // Find and invalidate lowest energy seam
    SeamCarving::invalidate_seam(packed_pixel_ptrs, validity, width, height);
    
    // Update system state
    shared_data.set_current_width(width - 1);
    shared_data.update_pixel_validity(validity);
    
    std::cout << "[Retarget] Removed seam, width: " << (width - 1) << std::endl;
}