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
        shared_data.wait_for_work();  // Sleep until work > 0

        while (shared_data.has_work() && running.load()) {
            shared_data.consume_work();  // Take one unit of work
            
            if (shared_data.get_current_width() > target_width) {
                remove_seam();
            }
        }
    }
}

void RetargetThread::remove_seam() {
    // Step 1: Quickly grab copies and release mutex
    auto pixel_ptrs_copy = shared_data.get_packed_pixel_ptrs();  // Quick copy
    auto validity_copy = shared_data.get_pixel_validity();       // Quick copy
    int width = shared_data.get_current_width();
    int height = shared_data.get_current_height();
    // Mutex released here!
    
    // Step 2: Do expensive work on copies (no mutex held)
    SeamCarving::calculate_energy_incremental(pixel_ptrs_copy, width, height);
    SeamCarving::invalidate_seam(pixel_ptrs_copy, validity_copy, width, height);
    
    // Step 3: Quickly update results and release mutex
    shared_data.set_current_width(width - 1);
    shared_data.update_pixel_validity(validity_copy);  // Quick update
    
    std::cout << "[Retarget] Removed seam, width: " << (width - 1) << std::endl;
}