#pragma once
#include <opencv2/opencv.hpp>

class Normalization {
public:
    enum class Strategy {
        MIN_MAX,           // [0, 1] range
        Z_SCORE,          // mean=0, std=1
        ROBUST,           // median-based, outlier resistant
        PERCENTILE        // clip to 5th-95th percentile then normalize
    };
    
    // Single entry point for all normalizations
    static void normalize(cv::Mat& map, Strategy strategy = Strategy::MIN_MAX);
    static void normalizeToRange(cv::Mat& map, float min_val, float max_val);
    
    // Utility for checking if map is already normalized
    static bool isNormalized(const cv::Mat& map, float tolerance = 0.01f);
    
private:
    static void applyMinMax(cv::Mat& map);
    static void applyZScore(cv::Mat& map);
    static void applyRobust(cv::Mat& map);
    static void applyPercentile(cv::Mat& map, float low_pct = 0.05f, float high_pct = 0.95f);
};