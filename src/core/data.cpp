#include "data.hpp"
#include "../utils/frame_utils.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energy_fuser.hpp"
#include <mutex>
#include <opencv2/opencv.hpp>

SharedData::SharedData() {
    std::cout << "[SharedData] Ready for first frame initialization" << std::endl;
}

void SharedData::update_original_frame(const cv::Mat& frame) {
    // Do expensive work outside lock
    cv::Mat scaled_frame = scale_frame_if_needed(frame);
    cv::Mat new_grayscale;
    cv::cvtColor(scaled_frame, new_grayscale, cv::COLOR_BGR2GRAY);
    
    // Quick lock for everything else
    std::lock_guard<std::mutex> lock(data_mutex);
    
    current_original = scaled_frame;
    current_grayscale = new_grayscale;
    
    if (!initialized) {
        initialize_pixel_data(scaled_frame);
        initialized = true;
    }
    
    repack_frame();  // Keep this inside, but make it faster
}

void SharedData::update_pixel_validity(const std::vector<std::vector<bool>>& validity) {
    std::lock_guard<std::mutex> lock(data_mutex);

    pixel_validity = validity;
    carving_generation.fetch_add(1, std::memory_order_release);
    repack_frame();
}

void SharedData::publish_motion_update() {
    motion_generation.fetch_add(1, std::memory_order_release);
}

void SharedData::initialize_pixel_data(const cv::Mat& first_frame) {
    int frame_width = first_frame.cols;
    int frame_height = first_frame.rows;
    
    std::cout << "[SharedData] Initializing for " << frame_width << "x" << frame_height << std::endl;
    
    // Initialize all arrays to actual frame size
    pixel_validity.resize(frame_width);
    movement_history.resize(frame_width);
    velocity_x.resize(frame_width);
    velocity_y.resize(frame_width);
    pixels.resize(frame_width);
    energy.resize(frame_width);
    
    for (int x = 0; x < frame_width; ++x) {
        pixel_validity[x].resize(frame_height, true);
        movement_history[x].resize(frame_height, 0.0f);
        velocity_x[x].resize(frame_height, 0.0f);
        velocity_y[x].resize(frame_height, 0.0f);
        pixels[x].resize(frame_height);
        energy[x].resize(frame_height, 0.0f);
        
        // Initialize PixelCore coordinates
        for (int y = 0; y < frame_height; ++y) {
            pixels[x][y].original_x = x;
            pixels[x][y].original_y = y;
        }
    }
    
    // Calculate initial energy using Sobel
    std::cout << "[SharedData] Calculating initial Sobel energy..." << std::endl;
    Sobel::calculate_sobel_energy(current_grayscale, pixels);
    
    // Fuse energies (just sobel for now, no motion yet)
    std::cout << "[SharedData] Fusing energy maps..." << std::endl;
    EnergyFuser::fuse_energy(pixels, frame_width, frame_height);
    
    // Set current dimensions
    set_current_width(frame_width);
    set_current_height(frame_height);
    
    std::cout << "[SharedData] Initialized " << calculate_memory_usage(frame_width, frame_height) 
              << "MB with Sobel energy" << std::endl;
}

void SharedData::repack_frame() {
    if (current_original.empty() || !initialized) return;
    
    int packed_width = get_current_width();
    int frame_height = current_original.rows;
    
    // Initialize packed structures if needed
    if (!packed_initialized || current_packed.rows != frame_height || current_packed.cols != packed_width) {
        current_packed = cv::Mat::zeros(frame_height, packed_width, CV_8UC3);
        
        current_packed_pixel_ptrs.resize(packed_width);
        for (auto& col : current_packed_pixel_ptrs) {
            col.resize(frame_height);
        }
        packed_initialized = true;
    }
    
    // Process each row
    for (int y = 0; y < frame_height; ++y) {
        // Pre-build list of valid x positions for this row
        std::vector<int> valid_x_positions;
        valid_x_positions.reserve(packed_width);  // Hint for better performance
        
        for (int read_x = 0; read_x < current_original.cols; ++read_x) {
            if (pixel_validity[read_x][y]) {
                valid_x_positions.push_back(read_x);
            }
        }
        
        // Now copy all valid pixels consecutively
        for (int write_x = 0; write_x < (int)valid_x_positions.size() && write_x < packed_width; ++write_x) {
            int read_x = valid_x_positions[write_x];
            
            // Tunnel RGB pixel to new position
            current_packed.at<cv::Vec3b>(y, write_x) = current_original.at<cv::Vec3b>(y, read_x);
            
            // Tunnel PixelCore pointer to new position  
            current_packed_pixel_ptrs[write_x][y] = &pixels[read_x][y];
        }
    }
}

int SharedData::calculate_memory_usage(int width, int height) const {
    int validity_size = width * height * sizeof(bool);
    int motion_size = width * height * sizeof(float) * 3;  // 3 motion arrays
    int pixels_size = width * height * sizeof(PixelCore);
    int energy_size = width * height * sizeof(float);
    
    return (validity_size + motion_size + pixels_size + energy_size) / (1024 * 1024);
}