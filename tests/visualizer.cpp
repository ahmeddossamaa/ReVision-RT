#include "../src/core/data.hpp"
#include "../src/utils/parameterManager.hpp"
#include "../src/threads/carver.hpp"
#include "../src/threads/motion.hpp"
#include "../src/utils/frameProcessor.hpp"
#include "../src/algorithms/sobel.hpp"
#include "../src/algorithms/depthEstimator.hpp"
#include "../src/algorithms/u2NetEstimator.hpp"
#include "../src/algorithms/sobelEstimator.hpp"
#include "../src/algorithms/energyFusion.hpp"
#include "../src/utils/opencv.hpp"
#include "../src/utils/logger.hpp"
#include <iostream>
#include <filesystem>
#include <thread>
#include <chrono>

// Build an 8-bit grayscale visualization from pixelPtrs, normalizing across valid pixels.
// field: 0 = energy, 1 = importanceCurrent, 2 = motionAccumulator
static cv::Mat buildPixelVis(const SharedData& data, int field) {
    const auto& ptrs = data.getPixelPtrs();
    int w = data.getWidth();
    int h = data.getHeight();

    if (ptrs.empty() || w <= 0 || h <= 0) return cv::Mat();

    cv::Mat vis(h, w, CV_8UC1, cv::Scalar(0));

    float minVal =  std::numeric_limits<float>::max();
    float maxVal = -std::numeric_limits<float>::max();

    // First pass: find range
    for (int x = 0; x < w && x < (int)ptrs.size(); ++x) {
        for (int y = 0; y < h && y < (int)ptrs[x].size(); ++y) {
            const PixelCore* p = ptrs[x][y];
            if (!p) continue;
            float v = 0.f;
            switch (field) {
                case 0: v = p->energy;             break;
                case 1: v = p->importanceCurrent;  break;
                case 2: v = p->motionAccumulator;  break;
            }
            if (v < minVal) minVal = v;
            if (v > maxVal) maxVal = v;
        }
    }

    float range = maxVal - minVal;
    bool normalize = (range > 1e-6f);

    // Second pass: fill image
    for (int x = 0; x < w && x < (int)ptrs.size(); ++x) {
        for (int y = 0; y < h && y < (int)ptrs[x].size(); ++y) {
            const PixelCore* p = ptrs[x][y];
            if (!p) continue;
            float v = 0.f;
            switch (field) {
                case 0: v = p->energy;             break;
                case 1: v = p->importanceCurrent;  break;
                case 2: v = p->motionAccumulator;  break;
            }
            float normalized = normalize ? (v - minVal) / range : 0.f;
            vis.at<uchar>(y, x) = static_cast<uchar>(std::clamp(normalized * 255.f, 0.f, 255.f));
        }
    }

    return vis;
}

int main(int argc, char* argv[]) {
    Logger::setLevel(LogLevel::INFO);

    if (argc < 3) {
        Logger::error("Usage: " + std::string(argv[0]) + " <width_ratio> <video_path>", "Visualizer");
        return 1;
    }

    float widthRatio = std::clamp(std::stof(argv[1]), 0.1f, 1.0f);
    std::string videoPath = argv[2];

    OpenCV source;
    if (!source.init_video(videoPath)) { Logger::error("Failed to open video", "Visualizer"); return 1; }
    if (!source.get_next_frame())      { Logger::error("Failed to read first frame", "Visualizer"); return 1; }

    cv::Mat scaled = source.get_current_frame().clone();
    if (scaled.empty()) { Logger::error("Empty first frame", "Visualizer"); return 1; }

    int targetWidth = static_cast<int>(scaled.cols * widthRatio);

    SharedData sharedData;
    sharedData.allocate(scaled.cols, scaled.rows);

    // === FUSION PIPELINE ===
    Logger::info("Running fusion pipeline on first frame...", "Visualizer");

    DepthEstimator   depthEstimator("../data/models/depth_anything_v2_vits.onnx");
    U2NetEstimator   saliencyEstimator("../data/models/u2net.onnx");
    SobelEstimator   sobelEstimator;
    EnergyFusion     fusion;

    cv::Mat depthMap    = depthEstimator.estimate(scaled);
    cv::Mat saliencyMap = saliencyEstimator.estimate(scaled);
    cv::Mat gradientMap = sobelEstimator.estimate(scaled);
    cv::Mat fusedEnergy = fusion.fuse(scaled, depthMap, saliencyMap, gradientMap);

    if (fusedEnergy.empty()) { Logger::error("Fusion failed", "Visualizer"); return 1; }

    auto& pixels = sharedData.getPixels();
    for (int x = 0; x < scaled.cols && x < (int)pixels.size(); ++x) {
        for (int y = 0; y < scaled.rows && y < (int)pixels[x].size(); ++y) {
            float e = fusedEnergy.at<float>(y, x);
            pixels[x][y].importanceCurrent = e;
            pixels[x][y].importanceBase    = e;
        }
    }

    sharedData.getInput() = scaled;
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    sharedData.getPreviousGray() = sharedData.getGray().clone();
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());

    ParameterManager params;
    CarverThread carver(sharedData, params);
    MotionThread motion(sharedData, params);

    carver.setTargetWidth(targetWidth);
    carver.start();

    Logger::info("Waiting for initial carving...", "Visualizer");
    while (carver.getState() == CarverState::INITIAL_CARVING)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    Logger::info("Initial carving done. Entering visualization loop.", "Visualizer");
    
    motion.start();

    // === WINDOWS ===
    const char* WN_ENERGY   = "Energy";
    const char* WN_IMPORT   = "Importance";
    const char* WN_MOTION   = "Motion Accumulator";
    const char* WN_PACKED   = "Packed";

    cv::namedWindow(WN_ENERGY,  cv::WINDOW_AUTOSIZE); cv::moveWindow(WN_ENERGY,    0,   0);
    cv::namedWindow(WN_IMPORT,  cv::WINDOW_AUTOSIZE); cv::moveWindow(WN_IMPORT,  500,   0);
    cv::namedWindow(WN_MOTION,  cv::WINDOW_AUTOSIZE); cv::moveWindow(WN_MOTION, 1000,   0);
    cv::namedWindow(WN_PACKED,  cv::WINDOW_AUTOSIZE); cv::moveWindow(WN_PACKED,    0, 530);

    Logger::info("Press 'q' or ESC to quit.", "Visualizer");

    while (source.get_next_frame()) {
        cv::Mat frame = source.get_current_frame().clone();
        if (frame.empty()) continue;

        {
            std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
            sharedData.getInput() = frame;
            FrameProcessor::convertToGray(frame, sharedData.getGray());
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(33)); // ~30 fps pacing

        // Build visualizations from pixelPtrs under structure lock
        cv::Mat visEnergy, visImport, visMotion, visPacked;
        {
            std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
            visEnergy  = buildPixelVis(sharedData, 0);
            visImport  = buildPixelVis(sharedData, 1);
            visMotion  = buildPixelVis(sharedData, 2);
            FrameProcessor::remapFrame(frame, sharedData.getMapX(), sharedData.getMapY(), visPacked);
        }

        if (!visEnergy.empty())  cv::imshow(WN_ENERGY,  visEnergy);
        if (!visImport.empty())  cv::imshow(WN_IMPORT,  visImport);
        if (!visMotion.empty())  cv::imshow(WN_MOTION,  visMotion);
        if (!visPacked.empty())  cv::imshow(WN_PACKED,  visPacked);

        int key = cv::waitKey(1);
        if (key == 'q' || key == 27) break;
    }

    motion.stop();
    carver.stop();
    source.release();
    cv::destroyAllWindows();

    return 0;
}
