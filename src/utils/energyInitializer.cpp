// src/utils/energyInitializer.cpp
#include "energyInitializer.hpp"
#include "../algorithms/depthEstimator.hpp"
#include "../algorithms/u2NetEstimator.hpp"
#include "../algorithms/sobelEstimator.hpp"
#include "../algorithms/energyFusion.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "frameProcessor.hpp"
#include "logger.hpp"
#include <filesystem>

EnergyInitializer::EnergyInitializer(
    const std::string& depthModel,
    const std::string& saliencyModel,
    bool fullPipeline
) : depthModelPath(depthModel)
  , saliencyModelPath(saliencyModel)
  , useFullPipeline(fullPipeline)
{
}

bool EnergyInitializer::initialize(const cv::Mat& frame, SharedData& sharedData) {
    if (frame.empty()) {
        Logger::error("Empty frame for energy initialization", "EnergyInitializer");
        return false;
    }
    
    // Check if models exist
    bool depthAvailable = std::filesystem::exists(depthModelPath);
    bool saliencyAvailable = std::filesystem::exists(saliencyModelPath);
    
    if (!useFullPipeline || (!depthAvailable && !saliencyAvailable)) {
        Logger::warn("Fusion models not available, using simple Sobel", "EnergyInitializer");
        return initializeSimple(frame, sharedData);
    }
    
    try {
        Logger::info("Initializing energy with fusion pipeline...", "EnergyInitializer");
        
        // 1. Depth estimation
        cv::Mat depthMap;
        if (depthAvailable) {
            Logger::info("Computing depth map...", "EnergyInitializer");
            DepthEstimator depthEstimator(depthModelPath);
            depthMap = depthEstimator.estimate(frame);
            
            if (depthMap.empty()) {
                Logger::warn("Depth estimation failed, skipping depth", "EnergyInitializer");
                depthMap = cv::Mat::zeros(frame.size(), CV_32F);
            }
        } else {
            depthMap = cv::Mat::zeros(frame.size(), CV_32F);
        }
        
        // 2. Saliency estimation
        cv::Mat saliencyMap;
        if (saliencyAvailable) {
            Logger::info("Computing saliency map...", "EnergyInitializer");
            U2NetEstimator saliencyEstimator(saliencyModelPath);
            saliencyMap = saliencyEstimator.estimate(frame);
            
            if (saliencyMap.empty()) {
                Logger::warn("Saliency estimation failed, skipping saliency", "EnergyInitializer");
                saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
            }
        } else {
            saliencyMap = cv::Mat::zeros(frame.size(), CV_32F);
        }
        
        // 3. Gradient estimation
        Logger::info("Computing gradient map...", "EnergyInitializer");
        SobelEstimator sobelEstimator;
        cv::Mat gradientMap = sobelEstimator.estimate(frame);
        
        if (gradientMap.empty()) {
            Logger::error("Gradient estimation failed", "EnergyInitializer");
            return false;
        }
        
        // 4. Fusion
        Logger::info("Fusing energy maps...", "EnergyInitializer");
        EnergyFusion fusion;
        cv::Mat fusedEnergy = fusion.fuse(frame, depthMap, saliencyMap, gradientMap);
        
        if (fusedEnergy.empty()) {
            Logger::error("Energy fusion failed", "EnergyInitializer");
            return false;
        }
        
        // 5. Apply to pixel grid
        Logger::info("Applying fused energy to pixel grid...", "EnergyInitializer");
        auto& pixels = sharedData.getPixels();
        for (int x = 0; x < frame.cols && x < static_cast<int>(pixels.size()); ++x) {
            for (int y = 0; y < frame.rows && y < static_cast<int>(pixels[x].size()); ++y) {
                float energy = fusedEnergy.at<float>(y, x);
                pixels[x][y].importanceCurrent = energy;
                pixels[x][y].importanceBase = energy;
            }
        }
        
        Logger::info("Energy fusion initialization complete", "EnergyInitializer");
        return true;
        
    } catch (const std::exception& e) {
        Logger::error("Fusion pipeline failed: " + std::string(e.what()), "EnergyInitializer");
        Logger::warn("Falling back to simple Sobel", "EnergyInitializer");
        return initializeSimple(frame, sharedData);
    }
}

bool EnergyInitializer::initializeSimple(const cv::Mat& frame, SharedData& sharedData) {
    Logger::info("Initializing energy with Sobel...", "EnergyInitializer");
    
    cv::Mat gray;
    FrameProcessor::convertToGray(frame, gray);
    
    Sobel::calculateSobelEnergy(gray, sharedData.getPixels());
    EnergyFuser::fuseEnergy(sharedData.getPixels(), frame.cols, frame.rows);
    
    Logger::info("Simple Sobel initialization complete", "EnergyInitializer");
    return true;
}