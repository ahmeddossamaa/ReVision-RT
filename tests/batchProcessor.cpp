#include "../src/core/data.hpp"
#include "../src/utils/parameterManager.hpp"
#include "../src/threads/carver.hpp"
#include "../src/threads/motion.hpp"
#include "../src/utils/frameProcessor.hpp"
#include "../src/utils/energyInitializer.hpp"
#include "../src/utils/opencv.hpp"
#include "../src/utils/logger.hpp"
#include <opencv2/opencv.hpp>
#include <iostream>
#include <filesystem>
#include <string>
#include <thread>
#include <chrono>


int processSingleVideo(const std::string& videoPath, float widthRatio) {
    OpenCV source;
    if (!source.init_video(videoPath)) return 1;
    if (!source.get_next_frame()) return 1;

    cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());
    if (scaled.empty()) return 1;

    int origW = scaled.cols, origH = scaled.rows;

    SharedData sharedData;
    sharedData.allocate(origW, origH);
    sharedData.getInput() = scaled;
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    sharedData.getPreviousGray() = sharedData.getGray().clone();
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());

    EnergyInitializer energyInit;
    if (!energyInit.initialize(scaled, sharedData)) {
        Logger::error("Energy initialization failed", "BatchProcessor");
        return 1;
    }

    ParameterManager params;
    CarverThread carver(sharedData, params);
    MotionThread motion(sharedData, params);

    int targetWidth = static_cast<int>(origW * widthRatio);
    carver.setTargetWidth(targetWidth);
    carver.start();
    motion.start();

    // Wait for initial carving to reach target width
    Logger::info("Waiting for initial carving to complete...", "BatchProcessor");
    while (carver.getState() == CarverState::INITIAL_CARVING)
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    Logger::info("Maintenance mode reached, starting recording", "BatchProcessor");

    int carvedWidth  = sharedData.getWidth();
    int carvedHeight = sharedData.getHeight();

    // Setup output writers
    std::filesystem::path inputPath(videoPath);
    std::string videoName = inputPath.stem().string();
    std::filesystem::path outputDir = "output";
    std::filesystem::create_directories(outputDir);

    double fps    = source.get_fps();
    auto   fourcc = cv::VideoWriter::fourcc('H', '2', '6', '4');

    cv::VideoWriter writerResult    ((outputDir / (videoName + "_result.mp4")).string(),       fourcc, fps, cv::Size(carvedWidth, carvedHeight));
    cv::VideoWriter writerOriginal  ((outputDir / (videoName + "_original.mp4")).string(),     fourcc, fps, cv::Size(origW, origH));
    cv::VideoWriter writerRevalidated((outputDir / (videoName + "_revalidated.mp4")).string(), fourcc, fps, cv::Size(origW, origH));
    cv::VideoWriter writerEnergy    ((outputDir / (videoName + "_energy.mp4")).string(),       fourcc, fps, cv::Size(carvedWidth, carvedHeight));

    if (!writerResult.isOpened() || !writerOriginal.isOpened() ||
        !writerRevalidated.isOpened() || !writerEnergy.isOpened()) {
        Logger::error("Failed to open one or more video writers", "BatchProcessor");
        motion.stop(); carver.stop(); source.release();
        return 1;
    }

    // Snapshot energy from pixelPtrs (carved space) as HOT colormap
    auto captureEnergy = [&]() -> cv::Mat {
        cv::Mat vis(carvedHeight, carvedWidth, CV_8UC1, cv::Scalar(0));
        std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
        auto& ptrs = sharedData.getPixelPtrs();
        int w = sharedData.getWidth(), h = sharedData.getHeight();
        for (int x = 0; x < w && x < (int)ptrs.size(); ++x)
            for (int y = 0; y < h && y < (int)ptrs[x].size(); ++y)
                if (ptrs[x][y])
                    vis.at<uchar>(y, x) = cv::saturate_cast<uchar>(ptrs[x][y]->importanceCurrent * 255.0f);
        cv::Mat color;
        cv::applyColorMap(vis, color, cv::COLORMAP_HOT);
        return color;
    };

    // Snapshot and reset the revalidated map so each frame shows only that frame's activity
    auto captureRevalidated = [&]() -> cv::Mat {
        std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
        cv::Mat snap = sharedData.getRevalidated().clone();
        sharedData.getRevalidated() = cv::Mat::zeros(origH, origW, CV_8UC3);
        return snap;
    };

    source.release();

    // Loop through the video NUM_LOOPS times, recording all streams
    cv::VideoCapture cap(videoPath);
    if (!cap.isOpened()) {
        Logger::error("Failed to reopen video for recording", "BatchProcessor");
        motion.stop(); carver.stop();
        return 1;
    }

    auto writeFrame = [&](const cv::Mat& orig) {
        {
            std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
            sharedData.getInput() = orig;
            FrameProcessor::convertToGray(orig, sharedData.getGray());
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(5));

        cv::Mat remapped;
        {
            std::lock_guard<std::mutex> lock(sharedData.getStructureMutex());
            FrameProcessor::remapFrame(orig, sharedData.getMapX(), sharedData.getMapY(), remapped);
        }

        if (remapped.empty()) return;

        writerResult.write(remapped);
        writerOriginal.write(orig);
        writerRevalidated.write(captureRevalidated());
        writerEnergy.write(captureEnergy());
    };

    // Pass 1: play through the full video once
    int frameCount = 0;
    cv::Mat lastFrame;
    cv::Mat frame;
    while (cap.read(frame)) {
        if (frame.empty()) continue;
        cv::Mat orig = FrameProcessor::scaleFrame(frame);
        if (orig.empty()) continue;
        lastFrame = orig;
        writeFrame(orig);
        frameCount++;
        if (frameCount % 100 == 0)
            Logger::info("Recorded " + std::to_string(frameCount) + " frames...", "BatchProcessor");
    }

    // Pass 2: keep feeding the last frame until the validation queue drains
    Logger::info("Video ended, waiting for retargeting queue to drain...", "BatchProcessor");
    int idleFrames = 0;
    constexpr int MAX_IDLE = 300; // safety cap (~1500 recorded frames at 5ms each)
    while (idleFrames < MAX_IDLE) {
        if (!lastFrame.empty()) writeFrame(lastFrame);
        frameCount++;
        idleFrames++;

        if (!sharedData.hasPixelsToValidate() && idleFrames > 10) {
            Logger::info("Queue drained after " + std::to_string(idleFrames) + " extra frames", "BatchProcessor");
            break;
        }
    }

    cap.release();
    motion.stop();
    carver.stop();

    writerResult.release();
    writerOriginal.release();
    writerRevalidated.release();
    writerEnergy.release();

    Logger::info("Done: " + std::to_string(frameCount) + " frames -> " + outputDir.string(), "BatchProcessor");
    return 0;
}

int main(int argc, char* argv[]) {
    try {
        Logger::setLevel(LogLevel::INFO);

        if (argc < 2) {
            Logger::error("Usage: " + std::string(argv[0]) + " <video_path> [width_ratio]", "BatchProcessor");
            Logger::info("Example: ./batchProcessor ../data/clip.mp4 0.75", "BatchProcessor");
            return 1;
        }

        std::string videoPath = argv[1];
        if (!std::filesystem::exists(videoPath)) {
            Logger::error("Video not found: " + videoPath, "BatchProcessor");
            return 1;
        }

        float widthRatio = 0.5f;
        if (argc >= 3)
            widthRatio = std::clamp(std::stof(argv[2]), 0.1f, 1.0f);

        Logger::info("Video: " + videoPath + "  ratio: " + std::to_string(widthRatio), "BatchProcessor");

        return processSingleVideo(videoPath, widthRatio);

    } catch (const std::exception& e) {
        Logger::error("Processing failed: " + std::string(e.what()), "BatchProcessor");
        return 1;
    }
}
