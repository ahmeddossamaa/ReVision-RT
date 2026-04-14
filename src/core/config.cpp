#include "config.hpp"
#include <fstream>
#include <sstream>
#include <iostream>

Config* Config::instance = nullptr;

Config& Config::get() {
    if (!instance) {
        instance = new Config();
    }
    return *instance;
}

bool Config::load_from_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    
    std::string line, section;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        
        if (line[0] == '[' && line.back() == ']') {
            section = line.substr(1, line.length() - 2);
            continue;
        }
        
        size_t pos = line.find('=');
        if (pos == std::string::npos) continue;
        
        std::string key = line.substr(0, pos);
        std::string value = line.substr(pos + 1);
        
        if (section == "frequencies") {
            if (key == "display_fps") frequencies.display_fps = std::stod(value);
            else if (key == "optical_flow_fps") frequencies.optical_flow_fps = std::stod(value);
            else if (key == "seam_carving_fps") frequencies.seam_carving_fps = std::stod(value);
            else if (key == "motion_fps") frequencies.motion_fps = std::stod(value);
            else if (key == "validator_fps") frequencies.validator_fps = std::stod(value);
        }
        else if (section == "algorithm") {
            if (key == "decay_min") algorithm.decay_min = std::stof(value);
            else if (key == "decay_max") algorithm.decay_max = std::stof(value);
            else if (key == "decay_beta") algorithm.decay_beta = std::stof(value);
            else if (key == "movement_threshold") algorithm.movement_threshold = std::stof(value);
            else if (key == "importance_alpha") algorithm.importance_alpha = std::stof(value);
            else if (key == "importance_beta") algorithm.importance_beta = std::stof(value);
            else if (key == "motion_boost") algorithm.motion_boost = std::stof(value);
        }
        else if (section == "performance") {
            if (key == "cache_size_kb") performance.cache_size_kb = std::stoi(value);
            else if (key == "batch_size") performance.batch_size = std::stoi(value);
            else if (key == "use_simd") performance.use_simd = (value == "true");
            else if (key == "thread_pool_size") performance.thread_pool_size = std::stoi(value);
        }
        else if (section == "debug") {
            if (key == "enable_logging") debug.enable_logging = (value == "true");
            else if (key == "show_seam_paths") debug.show_seam_paths = (value == "true");
            else if (key == "show_motion_vectors") debug.show_motion_vectors = (value == "true");
            else if (key == "show_importance_map") debug.show_importance_map = (value == "true");
            else if (key == "show_valid_pixels") debug.show_valid_pixels = (value == "true");
            else if (key == "log_level") debug.log_level = value;
        }
    }
    
    file.close();
    return true;
}

void Config::save_to_file(const std::string& filename) {
    std::ofstream file(filename);
    
    file << "[frequencies]\n";
    file << "display_fps=" << frequencies.display_fps << "\n";
    file << "optical_flow_fps=" << frequencies.optical_flow_fps << "\n";
    file << "seam_carving_fps=" << frequencies.seam_carving_fps << "\n\n";
    file << "motion_fps=" << frequencies.motion_fps << "\n";
    file << "validator_fps=" << frequencies.validator_fps << "\n\n";
    
    file << "[algorithm]\n";
    file << "decay_min=" << algorithm.decay_min << "\n";
    file << "decay_max=" << algorithm.decay_max << "\n";
    file << "decay_beta=" << algorithm.decay_beta << "\n";
    file << "movement_threshold=" << algorithm.movement_threshold << "\n";
    file << "importance_alpha=" << algorithm.importance_alpha << "\n";
    file << "importance_beta=" << algorithm.importance_beta << "\n";
    file << "motion_boost=" << algorithm.motion_boost << "\n\n";
    
    file << "[performance]\n";
    file << "cache_size_kb=" << performance.cache_size_kb << "\n";
    file << "batch_size=" << performance.batch_size << "\n";
    file << "use_simd=" << (performance.use_simd ? "true" : "false") << "\n";
    file << "thread_pool_size=" << performance.thread_pool_size << "\n\n";
    
    file << "[debug]\n";
    file << "enable_logging=" << (debug.enable_logging ? "true" : "false") << "\n";
    file << "show_seam_paths=" << (debug.show_seam_paths ? "true" : "false") << "\n";
    file << "show_motion_vectors=" << (debug.show_motion_vectors ? "true" : "false") << "\n";
    file << "show_importance_map=" << (debug.show_importance_map ? "true" : "false") << "\n";
    file << "show_valid_pixels=" << (debug.show_valid_pixels ? "true" : "false") << "\n";
    file << "log_level=" << debug.log_level << "\n";
    
    file.close();
}

void Config::reset_defaults() {
    frequencies = ThreadFrequencies{};
    algorithm = AlgorithmParams{};
    performance = Performance{};
    debug = Debug{};
}