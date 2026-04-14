// src/threads/motion.cpp
#include "motion.hpp"
#include "../algorithms/motionStatistics.hpp"
#include "../algorithms/sobel.hpp"
#include "../utils/config.hpp"
#include "../utils/logger.hpp"

namespace {
    constexpr float ACCUMULATOR_CAP  = 2.0f;
    constexpr int   SOBEL_INTERVAL   = 30;   // motion ticks between Sobel refreshes
}

MotionThread::MotionThread(SharedData& data, ParameterManager& params) 
    : sharedData(data)
    , params(params)
    , fpsTracker(Config::get().frequencies.motion_fps, 0.9f) {
    setTickRate(Config::get().frequencies.motion_fps);
}

MotionThread::~MotionThread() {
    stop();
}

// spawns the motion processing thread
void MotionThread::start() {
    if (running.load()) return;
    running.store(true);
    workerThread = std::thread(&MotionThread::runLoop, this);
    Logger::info("Motion thread started", "Motion");
}

// main loop
void MotionThread::runLoop() {
    while (running.load()) {
        if (!shouldTick()) {
            std::this_thread::sleep_for(std::chrono::microseconds(16));
            continue;
        }

        updateMotionMap();

        // if (sobelCounter.fetch_add(1) % SOBEL_INTERVAL == 0)
        //     updateSobel();

        processMotion();

        fpsTracker.tick();
        params.reportMotionFps(fpsTracker.getFps());
    }
}

// initializes previous motion buffer
void MotionThread::initPrevMotion(int w, int h) {
    if (prevMotion.size() != static_cast<size_t>(w) || 
        (w > 0 && prevMotion[0].size() != static_cast<size_t>(h))) {
        prevMotion.resize(w, std::vector<float>(h, 0.0f));
    }
}

// refreshes importanceBase for all pixels from current gray frame
void MotionThread::updateSobel() {
    cv::Mat currentGray;
    {
        std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
        cv::Mat& gray = sharedData.getGray();
        if (gray.empty()) return;
        currentGray = gray.clone();
    }
    Sobel::calculateSobelEnergy(currentGray, sharedData.getPixels());
}

// computes frame difference
void MotionThread::updateMotionMap() {
    cv::Mat currentGray;
    {
        std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
        cv::Mat& gray = sharedData.getGray();
        if (gray.empty()) return;
        currentGray = gray.clone();
    }

    cv::Mat& previousGray = sharedData.getPreviousGray();
    cv::Mat& motionMap = sharedData.getMotionMap();

    if (!previousGray.empty() && previousGray.size() == currentGray.size())
        cv::absdiff(currentGray, previousGray, motionMap);

    previousGray = std::move(currentGray);
}

// reads raw motion value
float MotionThread::getMotionRaw(const uchar* ptr, int stride, int x, int y) {
    return static_cast<float>(ptr[y * stride + x]);
}

// computes acceleration (second derivative)
float MotionThread::computeAcceleration(float currentMotion, float previousMotion) {
    return std::abs(currentMotion - previousMotion);
}

// applies decay and accumulates motion
void MotionThread::updateAccumulator(PixelCore& pixel, float motion, float beta) {
    pixel.motionAccumulator = std::min(ACCUMULATOR_CAP, pixel.motionAccumulator * beta + motion);
}

// computes final importance — absorbs importanceBase pulse then clears it
void MotionThread::updateImportance(PixelCore& pixel, float motionNorm, float median) {
    // Add only motion above the frame median — camera pan contributes 0
    float filteredMotion = std::max(0.0f, motionNorm - median);

    pixel.importanceCurrent = pixel.importanceCurrent * params.getBeta()
                            + pixel.importanceBase
                            + filteredMotion;
    pixel.importanceBase = 0.0f;
}

// computes revalidation score
float MotionThread::computeScore(float acceleration, float importance) {
    return acceleration * importance;
}

// queues pixel if score exceeds threshold
void MotionThread::checkAndQueueForValidation(PixelCore& pixel, float score, float threshold) {
    if (score > threshold && !sharedData.getValidity()[pixel.originalX][pixel.originalY]) {
        sharedData.queuePixelForValidation(&pixel);
    }
}

// processes single pixel
void MotionThread::processPixel(PixelCore& pixel, float motionRaw, float prevMotionVal,
                                 float beta, float median, float& outScore) {
    float motionNorm   = motionRaw / 255.0f;
    float acceleration = computeAcceleration(motionNorm, prevMotionVal);

    updateAccumulator(pixel, motionNorm, beta);
    updateImportance(pixel, motionNorm, median);

    outScore = computeScore(acceleration, pixel.importanceCurrent);
}

// histogram median — O(n), no allocation
float MotionThread::computeMedianMotion(const uchar* motionPtr, int stride, int w, int h) {
    int hist[256] = {};
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            hist[motionPtr[y * stride + x]]++;

    int half = (w * h) / 2;
    int cumulative = 0;
    for (int i = 0; i < 256; ++i) {
        cumulative += hist[i];
        if (cumulative >= half)
            return i / 255.0f;
    }
    return 0.0f;
}

// iterates all pixels, collects scores for threshold computation
void MotionThread::processAllPixels(const uchar* motionPtr, int stride, int w, int h, float beta) {
    auto& pixels = sharedData.getPixels();
    initPrevMotion(w, h);

    float alpha = params.getEmaSmoothingAlpha();
    float c     = params.getTriggerSensitivity();

    float median   = computeMedianMotion(motionPtr, stride, w, h);
    float scoreSum = 0.0f, scoreSqSum = 0.0f;
    int   count    = 0;

    std::vector<std::vector<float>> scores(w, std::vector<float>(h, 0.0f));

    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float motionRaw  = getMotionRaw(motionPtr, stride, x, y);
            float motionNorm = motionRaw / 255.0f;

            processPixel(pixels[x][y], motionRaw, prevMotion[x][y], beta, median, scores[x][y]);

            scoreSum   += scores[x][y];
            scoreSqSum += scores[x][y] * scores[x][y];
            count++;

            prevMotion[x][y] = motionNorm;
        }
    }

    if (count == 0) return;

    // Update score EMA for revalidation threshold
    float sMean = scoreSum / count;
    float sVar  = (scoreSqSum / count) - (sMean * sMean);
    scoreEmaMean = alpha * scoreEmaMean + (1.0f - alpha) * sMean;
    scoreEmaStd  = alpha * scoreEmaStd  + (1.0f - alpha) * std::sqrt(std::max(0.0f, sVar));

    float revalidationThreshold = scoreEmaMean + c * scoreEmaStd;

    // Second pass: queue pixels exceeding revalidation threshold
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            checkAndQueueForValidation(pixels[x][y], scores[x][y], revalidationThreshold);
        }
    }
}

// main entry point
void MotionThread::processMotion() {
    cv::Mat& motionMap = sharedData.getMotionMap();
    auto& pixels = sharedData.getPixels();

    if (motionMap.empty() || pixels.empty()) return;

    int origW = (int)pixels.size();
    int origH = (int)pixels[0].size();

    float beta = params.getBeta();

    processAllPixels(
        motionMap.ptr<uchar>(),
        motionMap.cols,
        origW,
        origH,
        beta
    );
}