#pragma once
#include "../core/data.hpp"
#include <opencv2/opencv.hpp>

class AdvancedEnergyFuser {
public:
    struct FusionWeights {
        float sobel_weight = 0.6f;
        float depth_weight = 0.0f;
        float saliency_weight = 0.4f;
    };
    
    static void fuseAdvancedEnergy(
        std::vector<std::vector<PixelCore>>& pixels,
        const cv::Mat& sobelMap,
        const cv::Mat& depthMap,
        const cv::Mat& saliencyMap,
        int width, int height,
        const FusionWeights& weights = FusionWeights{0.3f, 0.4f, 0.3f}
    );
    
    static void generateBaselineImportance(
        const cv::Mat& frame,
        cv::Mat& baselineMap
    );
    
private:
    static FusionWeights calculateAdaptiveWeights(
        const cv::Mat& frame,
        const cv::Mat& sobelMap,
        const cv::Mat& depthMap,
        const cv::Mat& saliencyMap
    );
    
    static void normalizeAndBlend(
        const cv::Mat& map1, const cv::Mat& map2, const cv::Mat& map3,
        const FusionWeights& weights,
        cv::Mat& result
    );
};