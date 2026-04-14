// src/algorithms/energyFusion.cpp
#include "energyFusion.hpp"
#include "../utils/logger.hpp"
#include <algorithm>
#include <numeric>

float EnergyFusion::assessDepthQuality(const cv::Mat& depthMap) {
    // Variance
    cv::Scalar mean, stddev;
    cv::meanStdDev(depthMap, mean, stddev);
    float variance = stddev[0] * stddev[0];
    
    // Edge density
    cv::Mat depth8u;
    depthMap.convertTo(depth8u, CV_8U, 255.0);
    cv::Mat edges;
    cv::Canny(depth8u, edges, 50, 150);
    float edgeDensity = cv::mean(edges)[0] / 255.0;
    
    // Extreme ratio
    cv::Mat extremeMask = (depthMap < 0.05) | (depthMap > 0.95);
    float extremeRatio = cv::mean(extremeMask)[0] / 255.0;
    
    float quality = variance * 0.4f + edgeDensity * 0.4f - extremeRatio * 0.2f;
    return std::max(0.0f, std::min(1.0f, quality));
}

float EnergyFusion::assessSaliencyQuality(const cv::Mat& saliencyMap) {
    // Contrast
    cv::Scalar mean, stddev;
    cv::meanStdDev(saliencyMap, mean, stddev);
    float contrast = stddev[0];
    
    // Peak ratio
    cv::Mat peakMask = saliencyMap > 0.7f;
    float peakRatio = cv::mean(peakMask)[0] / 255.0;
    
    // Edge coherence
    cv::Mat sal8u;
    saliencyMap.convertTo(sal8u, CV_8U, 255.0);
    cv::Mat edges;
    cv::Canny(sal8u, edges, 100, 200);
    float edgeCoherence = cv::mean(edges)[0] / 255.0;
    
    float quality = contrast * 0.5f + peakRatio * 0.3f + edgeCoherence * 0.2f;
    return std::max(0.0f, std::min(1.0f, quality));
}

float EnergyFusion::assessGradientQuality(const cv::Mat& gradientMap) {
    // Edge density
    cv::Mat edgeMask = gradientMap > 0.1f;
    float edgeDensity = cv::mean(edgeMask)[0] / 255.0;
    
    // Distribution
    float meanVal = cv::mean(gradientMap)[0];
    float distribution = 1.0f - std::abs(0.5f - meanVal);
    
    // Connectivity
    float connectivity = measureEdgeConnectivity(gradientMap);
    
    float quality = edgeDensity * 0.4f + distribution * 0.3f + connectivity * 0.3f;
    return std::max(0.0f, std::min(1.0f, quality));
}

float EnergyFusion::measureEdgeConnectivity(const cv::Mat& gradientMap) {
    cv::Mat binary;
    cv::threshold(gradientMap, binary, 0.2, 1.0, cv::THRESH_BINARY);
    binary.convertTo(binary, CV_8U, 255.0);
    
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);
    
    float totalLength = 0.0f;
    for (const auto& contour : contours) {
        totalLength += cv::arcLength(contour, false);
    }
    
    float normalizedLength = totalLength / (gradientMap.rows * gradientMap.cols) * 100.0f;
    return std::min(1.0f, normalizedLength);
}

ContentType EnergyFusion::analyzeContentType(const cv::Mat& image) {
    cv::Mat gray;
    if (image.channels() == 3) {
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
    } else {
        gray = image.clone();
    }
    
    // Texture analysis
    cv::Mat laplacian;
    cv::Laplacian(gray, laplacian, CV_64F);
    cv::Scalar mean, stddev;
    cv::meanStdDev(laplacian, mean, stddev);
    float textureVariance = stddev[0] * stddev[0];
    
    // Edge density
    cv::Mat edges;
    cv::Canny(gray, edges, 50, 150);
    float edgeDensity = cv::mean(edges)[0] / 255.0 * 100.0f;
    
    // Brightness distribution
    cv::meanStdDev(gray, mean, stddev);
    float brightnessStd = stddev[0];
    
    if (textureVariance > 1000 && edgeDensity > 30) {
        return ContentType::HIGH_TEXTURE;
    } else if (brightnessStd < 40 && edgeDensity < 20) {
        return ContentType::UNIFORM;
    } else if (edgeDensity > 50) {
        return ContentType::ARCHITECTURAL;
    } else {
        return ContentType::NATURAL;
    }
}

FusionWeights EnergyFusion::calculateAdaptiveWeights(const QualityMetrics& metrics, ContentType contentType) {
    // Base weights per content type
    FusionWeights baseWeights;
    
    switch (contentType) {
        case ContentType::HIGH_TEXTURE:
            baseWeights = {0.2f, 0.3f, 0.5f};
            break;
        case ContentType::UNIFORM:
            baseWeights = {0.4f, 0.5f, 0.1f};
            break;
        case ContentType::ARCHITECTURAL:
            baseWeights = {0.5f, 0.2f, 0.3f};
            break;
        case ContentType::NATURAL:
        default:
            baseWeights = {0.3f, 0.5f, 0.2f};
            break;
    }
    
    // Adjust weights based on quality
    float adjustedDepth = baseWeights.depth * (0.5f + 0.5f * metrics.depthQuality);
    float adjustedSaliency = baseWeights.saliency * (0.5f + 0.5f * metrics.saliencyQuality);
    float adjustedGradient = baseWeights.gradient * (0.5f + 0.5f * metrics.gradientQuality);
    
    // Normalize
    float total = adjustedDepth + adjustedSaliency + adjustedGradient;
    
    return {
        adjustedDepth / total,
        adjustedSaliency / total,
        adjustedGradient / total
    };
}

std::vector<cv::Mat> EnergyFusion::buildPyramid(const cv::Mat& img, int levels) {
    std::vector<cv::Mat> pyramid;
    pyramid.push_back(img.clone());
    
    cv::Mat current = img.clone();
    for (int i = 0; i < levels - 1; ++i) {
        cv::Mat down;
        cv::pyrDown(current, down);
        pyramid.push_back(down);
        current = down;
    }
    
    return pyramid;
}

cv::Mat EnergyFusion::multiScaleFusion(const cv::Mat& depth, const cv::Mat& saliency, 
                                       const cv::Mat& gradient, const FusionWeights& weights, int levels) {
    // Build pyramids
    auto depthPyramid = buildPyramid(depth, levels);
    auto saliencyPyramid = buildPyramid(saliency, levels);
    auto gradientPyramid = buildPyramid(gradient, levels);
    
    std::vector<cv::Mat> fusedPyramid;
    
    // Fuse at each level
    for (int level = 0; level < levels; ++level) {
        cv::Mat fused = weights.depth * depthPyramid[level] +
                       weights.saliency * saliencyPyramid[level] +
                       weights.gradient * gradientPyramid[level];
        fusedPyramid.push_back(fused);
    }
    
    // Reconstruct from pyramid
    cv::Mat result = fusedPyramid[levels - 1].clone();
    for (int i = levels - 2; i >= 0; --i) {
        cv::Mat upsampled;
        cv::pyrUp(result, upsampled);
        
        // Ensure same size
        cv::resize(upsampled, upsampled, fusedPyramid[i].size());
        
        // Blend
        cv::addWeighted(upsampled, 0.6, fusedPyramid[i], 0.4, 0, result);
    }
    
    // Ensure correct size
    cv::resize(result, result, depth.size());
    
    // Normalize
    cv::normalize(result, result, 0, 1, cv::NORM_MINMAX);
    
    return result;
}

cv::Mat EnergyFusion::postProcessEnergy(const cv::Mat& energyMap) {
    // Sharpen kernel
    cv::Mat kernel = (cv::Mat_<float>(3, 3) << 
        0, -1, 0,
        -1, 5, -1,
        0, -1, 0
    );
    
    cv::Mat sharpened;
    cv::filter2D(energyMap, sharpened, -1, kernel);
    
    // Blend
    cv::Mat enhanced;
    cv::addWeighted(energyMap, 0.7, sharpened, 0.3, 0, enhanced);
    
    // Clip to [0, 1]
    cv::threshold(enhanced, enhanced, 1.0, 1.0, cv::THRESH_TRUNC);
    cv::threshold(enhanced, enhanced, 0.0, 0.0, cv::THRESH_TOZERO);
    
    return enhanced;
}

cv::Mat EnergyFusion::fuse(const cv::Mat& image, const cv::Mat& depthMap, 
                           const cv::Mat& saliencyMap, const cv::Mat& gradientMap) {
    if (depthMap.empty() || saliencyMap.empty() || gradientMap.empty()) {
        Logger::error("Empty input maps", "EnergyFusion");
        return cv::Mat();
    }
    
    // Quality assessment
    QualityMetrics metrics;
    metrics.depthQuality = assessDepthQuality(depthMap);
    metrics.saliencyQuality = assessSaliencyQuality(saliencyMap);
    metrics.gradientQuality = assessGradientQuality(gradientMap);
    
    Logger::info("Quality - Depth: " + std::to_string(metrics.depthQuality) +
                " Saliency: " + std::to_string(metrics.saliencyQuality) +
                " Gradient: " + std::to_string(metrics.gradientQuality), "EnergyFusion");
    
    // Content analysis
    ContentType contentType = analyzeContentType(image);
    
    const char* contentNames[] = {"HIGH_TEXTURE", "UNIFORM", "ARCHITECTURAL", "NATURAL"};
    Logger::info("Content type: " + std::string(contentNames[static_cast<int>(contentType)]), "EnergyFusion");
    
    // Adaptive weighting
    FusionWeights weights = calculateAdaptiveWeights(metrics, contentType);
    
    Logger::info("Weights - Depth: " + std::to_string(weights.depth) +
                " Saliency: " + std::to_string(weights.saliency) +
                " Gradient: " + std::to_string(weights.gradient), "EnergyFusion");
    
    // Multi-scale fusion
    cv::Mat fused = multiScaleFusion(depthMap, saliencyMap, gradientMap, weights, 4);
    
    // Post-process
    cv::Mat enhanced = postProcessEnergy(fused);
    
    return enhanced;
}