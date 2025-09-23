#include "normalization.hpp"
#include "../utils/logger.hpp"
#include <algorithm>
#include <vector>

void Normalization::normalize(cv::Mat& map, Strategy strategy) {
    if (map.empty()) {
        Logger::warn("Empty map passed to normalize", "Normalization");
        return;
    }
    
    // Convert to CV_32F if needed
    if (map.type() != CV_32F) {
        map.convertTo(map, CV_32F);
    }
    
    switch (strategy) {
        case Strategy::MIN_MAX:
            applyMinMax(map);
            break;
        case Strategy::Z_SCORE:
            applyZScore(map);
            break;
        case Strategy::ROBUST:
            applyRobust(map);
            break;
        case Strategy::PERCENTILE:
            applyPercentile(map);
            break;
    }
}

void Normalization::normalizeToRange(cv::Mat& map, float min_val, float max_val) {
    if (map.empty()) return;
    
    // First normalize to [0,1]
    applyMinMax(map);
    
    // Scale to desired range
    map = map * (max_val - min_val) + min_val;
}

bool Normalization::isNormalized(const cv::Mat& map, float tolerance) {
    if (map.empty()) return false;
    
    double minVal, maxVal;
    cv::minMaxLoc(map, &minVal, &maxVal);
    
    return (minVal >= -tolerance && maxVal <= 1.0f + tolerance);
}

void Normalization::applyMinMax(cv::Mat& map) {
    double minVal, maxVal;
    cv::minMaxLoc(map, &minVal, &maxVal);
    
    if (std::abs(maxVal - minVal) < 1e-8) {
        // Constant map - set to zero
        map.setTo(0.0f);
        Logger::debug("Constant map detected, set to zero", "Normalization");
        return;
    }
    
    map = (map - minVal) / (maxVal - minVal);
    Logger::debug("Min-max normalization: [" + std::to_string(minVal) + ", " + 
                  std::to_string(maxVal) + "] -> [0, 1]", "Normalization");
}

void Normalization::applyZScore(cv::Mat& map) {
    cv::Scalar mean, stddev;
    cv::meanStdDev(map, mean, stddev);
    
    if (stddev[0] < 1e-8) {
        map.setTo(0.0f);
        Logger::debug("Zero variance map detected, set to zero", "Normalization");
        return;
    }
    
    map = (map - mean[0]) / stddev[0];
    Logger::debug("Z-score normalization: mean=" + std::to_string(mean[0]) + 
                  ", std=" + std::to_string(stddev[0]), "Normalization");
}

void Normalization::applyRobust(cv::Mat& map) {
    // Use median and MAD (Median Absolute Deviation) for outlier resistance
    std::vector<float> values;
    values.reserve(map.total());
    
    // Flatten matrix to vector
    for (int i = 0; i < map.rows; ++i) {
        for (int j = 0; j < map.cols; ++j) {
            values.push_back(map.at<float>(i, j));
        }
    }
    
    // Calculate median
    std::sort(values.begin(), values.end());
    float median = values[values.size() / 2];
    
    // Calculate MAD
    std::vector<float> abs_deviations;
    abs_deviations.reserve(values.size());
    for (float val : values) {
        abs_deviations.push_back(std::abs(val - median));
    }
    std::sort(abs_deviations.begin(), abs_deviations.end());
    float mad = abs_deviations[abs_deviations.size() / 2];
    
    if (mad < 1e-8) {
        map.setTo(0.0f);
        Logger::debug("Zero MAD detected, set to zero", "Normalization");
        return;
    }
    
    // Robust normalization: (x - median) / (1.4826 * MAD)
    // 1.4826 makes MAD consistent with std for normal distributions
    float scale = 1.4826f * mad;
    map = (map - median) / scale;
    
    Logger::debug("Robust normalization: median=" + std::to_string(median) + 
                  ", MAD=" + std::to_string(mad), "Normalization");
}

void Normalization::applyPercentile(cv::Mat& map, float low_pct, float high_pct) {
    std::vector<float> values;
    values.reserve(map.total());
    
    // Flatten matrix to vector
    for (int i = 0; i < map.rows; ++i) {
        for (int j = 0; j < map.cols; ++j) {
            values.push_back(map.at<float>(i, j));
        }
    }
    
    std::sort(values.begin(), values.end());
    
    int low_idx = static_cast<int>(values.size() * low_pct);
    int high_idx = static_cast<int>(values.size() * high_pct);
    
    float low_val = values[low_idx];
    float high_val = values[high_idx];
    
    if (std::abs(high_val - low_val) < 1e-8) {
        map.setTo(0.0f);
        Logger::debug("No range after percentile clipping, set to zero", "Normalization");
        return;
    }
    
    // Clip to percentile range then normalize
    cv::threshold(map, map, high_val, high_val, cv::THRESH_TRUNC);
    cv::threshold(map, map, low_val, 0, cv::THRESH_TOZERO);
    map = (map - low_val) / (high_val - low_val);
    
    Logger::debug("Percentile normalization: [" + std::to_string(low_val) + ", " + 
                  std::to_string(high_val) + "] -> [0, 1]", "Normalization");
}