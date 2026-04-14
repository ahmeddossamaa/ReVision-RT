// src/algorithms/energyFusion.hpp
#pragma once
#include <opencv2/opencv.hpp>
#include <string>

enum class ContentType {
    HIGH_TEXTURE,
    UNIFORM,
    ARCHITECTURAL,
    NATURAL
};

struct QualityMetrics {
    float depthQuality;
    float saliencyQuality;
    float gradientQuality;
};

struct FusionWeights {
    float depth;
    float saliency;
    float gradient;
};

class EnergyFusion {
private:
    // Quality assessment
    float assessDepthQuality(const cv::Mat& depthMap);
    float assessSaliencyQuality(const cv::Mat& saliencyMap);
    float assessGradientQuality(const cv::Mat& gradientMap);
    
    float measureEdgeConnectivity(const cv::Mat& gradientMap);
    
    // Content analysis
    ContentType analyzeContentType(const cv::Mat& image);
    
    // Adaptive weighting
    FusionWeights calculateAdaptiveWeights(const QualityMetrics& metrics, ContentType contentType);
    
    // Multi-scale fusion
    std::vector<cv::Mat> buildPyramid(const cv::Mat& img, int levels);
    cv::Mat multiScaleFusion(const cv::Mat& depth, const cv::Mat& saliency, 
                            const cv::Mat& gradient, const FusionWeights& weights, int levels = 4);
    
    // Post-processing
    cv::Mat postProcessEnergy(const cv::Mat& energyMap);
    
public:
    EnergyFusion() = default;
    
    cv::Mat fuse(const cv::Mat& image, const cv::Mat& depthMap, 
                 const cv::Mat& saliencyMap, const cv::Mat& gradientMap);
};