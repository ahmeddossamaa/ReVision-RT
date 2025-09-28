#include "data.hpp"
#include "../utils/frameProcessor.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "../utils/logger.hpp"

void SharedData::allocate(int w, int h) {
    if (w <= 0 || h <= 0) return;
    
    std::lock_guard<std::mutex> guard(dataLock);
    
    width.store(w);
    height.store(h);
    
    pixels.resize(w, std::vector<PixelCore>(h));
    pixelPtrs.resize(w, std::vector<PixelCore*>(h));
    validity.resize(w, std::vector<bool>(h, true));
    rowWidths.resize(h, w);
    
    for (int x = 0; x < w; ++x) {
        for (int y = 0; y < h; ++y) {
            pixels[x][y].setPosition(x, y);
            pixelPtrs[x][y] = &pixels[x][y];
        }
    }
    
    mapX = cv::Mat::zeros(h, w, CV_32F);
    mapY = cv::Mat::zeros(h, w, CV_32F);
    input = cv::Mat::zeros(h, w, CV_8UC3);
    gray = cv::Mat::zeros(h, w, CV_8UC1);
    packed = cv::Mat::zeros(h, w, CV_8UC3);
    previousGray = cv::Mat::zeros(h, w, CV_8UC1);
    motionMap = cv::Mat::zeros(h, w, CV_8UC1);
    
    Logger::info("Allocated arrays for " + std::to_string(w) + "x" + std::to_string(h), "SharedData");
}

void SharedData::updateMotionMap(float threshold) {
    if (previousGray.empty() || gray.empty()) return;
    
    cv::absdiff(gray, previousGray, motionMap);
    previousGray = gray.clone();
}

void SharedData::updateEnergyFromMotion(float motionWeight) {
    if (motionMap.empty() || pixels.empty()) return;
    
    int w = getWidth();
    int h = getHeight();
    const uchar* motionPtr = motionMap.ptr<uchar>();
    int stride = motionMap.cols;
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            PixelCore& pixel = pixels[x][y];
            
            float motionValue = motionPtr[y * stride + x];
            if (motionValue > 10.0f) {
                // Scale motion to DOMINATE importanceBase
                float scaledMotion = (motionValue / 255.0f) * 150.0f;  // 3x stronger than max importanceBase
                pixel.currentMotion = pixel.currentMotion * 0.85f + scaledMotion;  // Slower decay
                pixel.motionResidue = pixel.motionResidue * 0.95f + scaledMotion * 0.2f;  // More residue
            } else {
                pixel.currentMotion *= 0.85f;
                pixel.motionResidue *= 0.95f;
            }
            
            pixel.importanceCurrent = pixel.importanceBase + pixel.currentMotion + pixel.motionResidue;
        }
    }
}

bool SharedData::hasMotionInInvalidAreas(float threshold) const {
    if (motionMap.empty() || validity.empty()) return false;
    
    int w = getWidth();
    int h = getHeight();
    
    for (int x = 0; x < w && x < static_cast<int>(validity.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(validity[x].size()); ++y) {
            if (!validity[x][y] && motionMap.at<uchar>(y, x) > threshold) {
                return true;
            }
        }
    }
    
    return false;
}

cv::Mat SharedData::getImportanceVisualization() const {
    if (pixels.empty()) return cv::Mat();
    
    int w = getWidth();
    int h = getHeight();
    cv::Mat importance(h, w, CV_8UC1);
    
    // Find min/max for visualization only
    float minVal = std::numeric_limits<float>::max();
    float maxVal = std::numeric_limits<float>::lowest();
    
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float val = pixels[x][y].importanceCurrent;
            minVal = std::min(minVal, val);
            maxVal = std::max(maxVal, val);
        }
    }
    
    // Normalize only for display
    float range = maxVal - minVal;
    if (range > 0.001f) {
        for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
            for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
                float normalized = (pixels[x][y].importanceCurrent - minVal) / range;
                importance.at<uchar>(y, x) = static_cast<uchar>(normalized * 255.0f);
            }
        }
    }
    
    return importance;
}