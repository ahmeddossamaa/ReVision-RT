#include "advancedEnergyFuser.hpp"
#include "depthEstimation.hpp"
#include "saliencyDetection.hpp"
#include "sobel.hpp"
#include "../utils/logger.hpp"
#include "normalization.hpp"  // NEW

void AdvancedEnergyFuser::fuseAdvancedEnergy(
    std::vector<std::vector<PixelCore>>& pixels,
    const cv::Mat& sobelMap,
    const cv::Mat& depthMap, 
    const cv::Mat& saliencyMap,
    int width, int height,
    const FusionWeights& weights) {
    
    if (pixels.empty() || sobelMap.empty() || depthMap.empty() || saliencyMap.empty()) {
        Logger::warn("Empty input data for advanced fusion", "AdvancedEnergyFuser");
        return;
    }
    
    Logger::info("Fusing energy maps with weights: sobel=" + std::to_string(weights.sobel_weight) + 
                 " depth=" + std::to_string(weights.depth_weight) + 
                 " saliency=" + std::to_string(weights.saliency_weight), "AdvancedEnergyFuser");
    
    int processedPixels = 0;
    for (int x = 0; x < width && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < height && y < static_cast<int>(pixels[x].size()); ++y) {
            PixelCore& pixel = pixels[x][y];
            
            // Sample from each map
            float sobelValue = (y < sobelMap.rows && x < sobelMap.cols) ? 
                sobelMap.at<float>(y, x) : 0.0f;
            float depthValue = (y < depthMap.rows && x < depthMap.cols) ? 
                depthMap.at<float>(y, x) : 0.0f;
            float saliencyValue = (y < saliencyMap.rows && x < saliencyMap.cols) ? 
                saliencyMap.at<float>(y, x) : 0.0f;
            
            // Weighted fusion
            pixel.importanceCurrent = (weights.sobel_weight * sobelValue) + 
                                    (weights.depth_weight * depthValue) + 
                                    (weights.saliency_weight * saliencyValue);
            
            // Ensure valid range
            pixel.importanceCurrent = std::max(0.0f, std::min(1.0f, pixel.importanceCurrent));
            
            processedPixels++;
        }
    }
    
    Logger::debug("Advanced fusion completed for " + std::to_string(processedPixels) + " pixels", "AdvancedEnergyFuser");
}

void AdvancedEnergyFuser::generateBaselineImportance(
    const cv::Mat& frame,
    cv::Mat& baselineMap) {
    
    Logger::info("Generating baseline importance from frame " + 
                 std::to_string(frame.cols) + "x" + std::to_string(frame.rows), "AdvancedEnergyFuser");
    
    cv::Mat depthMap, saliencyMap, sobelMap;
    
    // Load models if needed
    // if (!DepthEstimation::loadModel()) {
    //     Logger::error("Failed to load depth model", "AdvancedEnergyFuser");
    //     return;
    // }
    
    if (!SaliencyDetection::loadModel()) {
        Logger::error("Failed to load saliency model", "AdvancedEnergyFuser");
        return;
    }
    
    // Generate depth map
    DepthEstimation::calculateDepthMap(frame, depthMap);
    cv::imshow("DEBUG: Depth Map", depthMap);
    
    // Generate saliency map
    SaliencyDetection::calculateSaliencyMap(frame, saliencyMap);
    cv::imshow("DEBUG: Saliency Map", saliencyMap);
    
    // Calculate Sobel
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    cv::Mat gradX, gradY, absGradX, absGradY;
    cv::Sobel(gray, gradX, CV_16S, 1, 0, 3);
    cv::Sobel(gray, gradY, CV_16S, 0, 1, 3);
    cv::convertScaleAbs(gradX, absGradX);
    cv::convertScaleAbs(gradY, absGradY);
    cv::addWeighted(absGradX, 0.5, absGradY, 0.5, 0, sobelMap);
    sobelMap.convertTo(sobelMap, CV_32F, 1.0/255.0);
    Normalization::normalize(sobelMap, Normalization::Strategy::MIN_MAX);
    cv::imshow("DEBUG: Sobel Map", sobelMap);
    
    // Fusion
    FusionWeights weights = calculateAdaptiveWeights(frame, sobelMap, depthMap, saliencyMap);
    normalizeAndBlend(sobelMap, depthMap, saliencyMap, weights, baselineMap);
    cv::imshow("DEBUG: Fused Energy Map", baselineMap);
    
    Logger::info("Baseline importance generation completed", "AdvancedEnergyFuser");
}

AdvancedEnergyFuser::FusionWeights AdvancedEnergyFuser::calculateAdaptiveWeights(
    const cv::Mat& frame,
    const cv::Mat& sobelMap,
    const cv::Mat& depthMap,
    const cv::Mat& saliencyMap) {
    
    FusionWeights weights;
    
    // Analyze content characteristics
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
    
    // Texture analysis
    cv::Mat laplacian;
    cv::Laplacian(gray, laplacian, CV_64F);
    cv::Scalar meanLap, stdLap;
    cv::meanStdDev(laplacian, meanLap, stdLap);
    float textureVariance = stdLap[0] * stdLap[0];
    
    // Edge density
    cv::Mat edges;
    cv::Canny(gray, edges, 50, 150);
    float edgeDensity = cv::mean(edges)[0] / 255.0f;
    
    // Adapt weights based on content
    if (textureVariance > 1000 && edgeDensity > 0.3f) {
        // High texture content - emphasize sobel
        weights.sobel_weight = 0.5f;
        weights.depth_weight = 0.2f;
        weights.saliency_weight = 0.3f;
    } else if (edgeDensity < 0.2f) {
        // Low edge content - emphasize saliency and depth
        weights.sobel_weight = 0.1f;
        weights.depth_weight = 0.4f;
        weights.saliency_weight = 0.5f;
    } else {
        // Balanced content - default weights
        weights.sobel_weight = 0.3f;
        weights.depth_weight = 0.4f;
        weights.saliency_weight = 0.3f;
    }
    
    Logger::debug("Adaptive weights: sobel=" + std::to_string(weights.sobel_weight) + 
                  " depth=" + std::to_string(weights.depth_weight) + 
                  " saliency=" + std::to_string(weights.saliency_weight), "AdvancedEnergyFuser");
    
    return weights;
}

void AdvancedEnergyFuser::normalizeAndBlend(
    const cv::Mat& map1, const cv::Mat& map2, const cv::Mat& map3,
    const FusionWeights& weights,
    cv::Mat& result) {
    
    // Verify all inputs are normalized (debug check)
    if (!Normalization::isNormalized(map1)) {
        Logger::warn("Map1 not properly normalized", "AdvancedEnergyFuser");
    }
    if (!Normalization::isNormalized(map2)) {
        Logger::warn("Map2 not properly normalized", "AdvancedEnergyFuser");
    }
    if (!Normalization::isNormalized(map3)) {
        Logger::warn("Map3 not properly normalized", "AdvancedEnergyFuser");
    }
    
    // Resize to match target size (no normalization)
    cv::Mat resized2, resized3;
    cv::Size targetSize = map1.size();
    
    if (map2.size() != targetSize) {
        cv::resize(map2, resized2, targetSize);
    } else {
        resized2 = map2;
    }
    
    if (map3.size() != targetSize) {
        cv::resize(map3, resized3, targetSize);
    } else {
        resized3 = map3;
    }
    
    // Raw weighted blend (all inputs already [0,1])
    result = weights.sobel_weight * map1 + 
             weights.depth_weight * resized2 + 
             weights.saliency_weight * resized3;
    
    // SINGLE final normalization (optional, since weighted sum of [0,1] should stay [0,1])
    // Only needed if weights don't sum to 1.0
    float weightSum = weights.sobel_weight + weights.depth_weight + weights.saliency_weight;
    if (std::abs(weightSum - 1.0f) > 0.01f) {
        Normalization::normalize(result, Normalization::Strategy::MIN_MAX);
        Logger::debug("Final normalization applied (weight sum: " + std::to_string(weightSum) + ")", "AdvancedEnergyFuser");
    }
}