#pragma once
#include <string>

class Config {
private:
    static Config* instance;
    Config() = default;

public:
    static Config& get();
    
    struct ThreadFrequencies {
        double display_fps = 60.0;
        double optical_flow_fps = 4.0;
        double seam_carving_fps = 10.0;
        double motion_fps = 30.0;
        double validator_fps = 10.0;
    } frequencies;
    
    struct AlgorithmParams {
        float decay_min = 0.8f;
        float decay_max = 0.95f;
        float decay_beta = 2.0f;
        float movement_threshold = 10.0f;
        float importance_alpha = 0.7f;
        float importance_beta = 0.3f;
        float motion_boost = 0.2f;
    } algorithm;
    
    struct Performance {
        int cache_size_kb = 512;
        int batch_size = 32;
        bool use_simd = true;
        int thread_pool_size = 4;
    } performance;
    
    struct Debug {
        bool enable_logging = false;
        bool show_seam_paths = false;
        bool show_motion_vectors = false;
        bool show_importance_map = false;
        bool show_valid_pixels = false;
        std::string log_level = "DEBUG";
    } debug;
    
    bool load_from_file(const std::string& filename);
    void save_to_file(const std::string& filename);
    void reset_defaults();
};