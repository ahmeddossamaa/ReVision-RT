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
void MotionThread::updateImportance(PixelCore& pixel, float motionNorm, float threshold) {
    float filteredMotion = motionNorm  > threshold ? motionNorm              : 0.0f;
    float filteredBase   = pixel.importanceBase > threshold ? pixel.importanceBase : 0.0f;

    pixel.importanceCurrent = pixel.importanceCurrent * params.getBeta()
                            + filteredBase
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
                                 float beta, float threshold, float& outScore) {
    float motionNorm = motionRaw / 255.0f;
    float acceleration = computeAcceleration(motionNorm, prevMotionVal);

    updateAccumulator(pixel, motionNorm, beta);
    updateImportance(pixel, motionNorm, threshold);

    outScore = computeScore(acceleration, pixel.importanceCurrent);
}

// iterates all pixels, collects scores for threshold computation
void MotionThread::processAllPixels(const uchar* motionPtr, int stride, int w, int h, float beta) {
    auto& pixels = sharedData.getPixels();
    initPrevMotion(w, h);
    
    const float motionThreshold = Config::get().algorithm.movement_threshold / 255.0f;

    float scoreSum = 0.0f;
    float scoreSqSum = 0.0f;
    int count = 0;

    // First pass: update pixels, collect scores
    std::vector<std::vector<float>> scores(w, std::vector<float>(h, 0.0f));

    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            float motionRaw = getMotionRaw(motionPtr, stride, x, y);
            float motionNorm = motionRaw / 255.0f;

            processPixel(pixels[x][y], motionRaw, prevMotion[x][y], beta, motionThreshold, scores[x][y]);
            
            scoreSum += scores[x][y];
            scoreSqSum += scores[x][y] * scores[x][y];
            count++;
            
            prevMotion[x][y] = motionNorm;
        }
    }
    
    // Compute threshold from EMA-smoothed stats
    if (count == 0) return;
    
    float frameMean = scoreSum / count;
    float frameVariance = (scoreSqSum / count) - (frameMean * frameMean);
    float frameStd = std::sqrt(std::max(0.0f, frameVariance));
    
    float alpha = params.getEmaSmoothingAlpha();
    float c = params.getTriggerSensitivity();
    
    static float emaMean = 0.0f;
    static float emaStd = 0.0f;
    emaMean = alpha * emaMean + (1.0f - alpha) * frameMean;
    emaStd = alpha * emaStd + (1.0f - alpha) * frameStd;
    
    float threshold = emaMean + c * emaStd;
    
    // Second pass: queue pixels exceeding threshold
    for (int x = 0; x < w && x < static_cast<int>(pixels.size()); ++x) {
        for (int y = 0; y < h && y < static_cast<int>(pixels[x].size()); ++y) {
            checkAndQueueForValidation(pixels[x][y], scores[x][y], threshold);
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