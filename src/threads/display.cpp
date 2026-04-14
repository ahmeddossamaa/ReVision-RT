#include "display.hpp"
#include <filesystem>
#include <ctime>

DisplayThread::DisplayThread(SharedData& data, OpenCV& cameraRef) 
    : sharedData(data), camera(cameraRef) {
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / targetFps));
    setTickRate(Config::get().frequencies.display_fps);
}

DisplayThread::~DisplayThread() {
    stop();
}

void DisplayThread::start() {
    if (running.load()) return;

    cv::namedWindow("ReVision-RT", cv::WINDOW_NORMAL);
    cv::resizeWindow("ReVision-RT", 1280, 720);

    running.store(true);
    workerThread = std::thread(&DisplayThread::runLoop, this);
    Logger::info("Thread started at " + std::to_string(targetFps) + " FPS", "Display");
}

void DisplayThread::setFps(double fps) {
    if (fps <= 0) return;
    
    targetFps = fps;
    frameDuration = std::chrono::microseconds(static_cast<int>(1000000.0 / fps));
}

void DisplayThread::runLoop() {
    const cv::Size panelSize(640, 360);
    const cv::Size compositeSize(panelSize.width * 2, panelSize.height * 2);

    std::filesystem::create_directories("output");
    auto now = std::chrono::system_clock::now();
    auto t   = std::chrono::system_clock::to_time_t(now);
    char ts[32];
    std::strftime(ts, sizeof(ts), "%Y%m%d_%H%M%S", std::localtime(&t));
    std::string outPath = std::string("output/recording_") + ts + ".mp4";

    cv::VideoWriter recorder(outPath,
        cv::VideoWriter::fourcc('H','2','6','4'),
        Config::get().frequencies.display_fps,
        compositeSize);

    if (recorder.isOpened())
        Logger::info("Recording to " + outPath, "Display");
    else
        Logger::warn("Could not open recorder, display-only mode", "Display");

    auto toColor = [](const cv::Mat& m) -> cv::Mat {
        if (m.empty()) return cv::Mat::zeros(1, 1, CV_8UC3);
        cv::Mat out;
        if (m.channels() == 1) cv::cvtColor(m, out, cv::COLOR_GRAY2BGR);
        else m.copyTo(out);
        return out;
    };

    auto makePanel = [&](cv::Mat panel, const std::string& label) -> cv::Mat {
        cv::Mat canvas(panelSize, CV_8UC3, cv::Scalar(0, 0, 0));
        if (!panel.empty()) {
            float scale = std::min((float)panelSize.width  / panel.cols,
                                   (float)panelSize.height / panel.rows);
            cv::Size fitted(panel.cols * scale, panel.rows * scale);
            cv::Mat resized;
            cv::resize(panel, resized, fitted);
            int xOff = (panelSize.width  - fitted.width)  / 2;
            int yOff = (panelSize.height - fitted.height) / 2;
            resized.copyTo(canvas(cv::Rect(xOff, yOff, fitted.width, fitted.height)));
        }
        cv::putText(canvas, label, cv::Point(8, 24),
                    cv::FONT_HERSHEY_SIMPLEX, 0.7, cv::Scalar(255, 255, 255), 2, cv::LINE_AA);
        return canvas;
    };

    while (running.load()) {
        cv::Mat original    = sharedData.getInput();
        cv::Mat packed      = sharedData.getPacked();
        cv::Mat importance  = sharedData.getImportanceVisualization();
        cv::Mat revalidated = sharedData.getRevalidated();

        if (packed.empty()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }

        // Apply colormap to importance (grayscale → HOT)
        cv::Mat importanceColor;
        cv::applyColorMap(toColor(importance), importanceColor, cv::COLORMAP_HOT);

        cv::Mat top, bottom, composite;
        cv::hconcat(makePanel(toColor(original),    "Original"),
                    makePanel(toColor(packed),       "Result"),    top);
        cv::hconcat(makePanel(importanceColor,       "Energy"),
                    makePanel(toColor(revalidated),  "Revalidated"), bottom);
        cv::vconcat(top, bottom, composite);

        cv::imshow("ReVision-RT", composite);
        if (recorder.isOpened()) recorder.write(composite);

        int key = cv::waitKey(1);
        if (key == 27 || key == 'q') {
            running.store(false);
            break;
        }

        framesRendered.fetch_add(1);
    }

    recorder.release();
    cv::destroyAllWindows();
}

double DisplayThread::getActualFps() const { return targetFps; }
double DisplayThread::getAvgFrameTime() const { return 1000.0 / targetFps; }