#include "appRunner.hpp"
#include "../core/data.hpp"
#include "../threads/display.hpp"
#include "../threads/retarget.hpp"
#include "../threads/motion.hpp"
#include "../threads/validator.hpp"
#include "../utils/frameProcessor.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "../utils/opencv.hpp"
#include "../utils/logger.hpp"
#include <iostream>
#include <thread>

int AppRunner::run(bool isCamera, const float widthRatio, const std::string& videoPath) {
    OpenCV source;
    if (isCamera) {
        if (!source.init_camera(0)) return 1;
    } else {
        if (!source.init_video(videoPath)) return 1;
    }
    
    if (!source.get_next_frame()) return 1;
    
    cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());
    if (scaled.empty()) return 1;
    
    SharedData sharedData;
    sharedData.allocate(scaled.cols, scaled.rows);
    sharedData.getInput() = scaled;
    
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    sharedData.getPreviousGray() = sharedData.getGray().clone();
    
    Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
    EnergyFuser::fuseEnergy(sharedData.getPixels(), scaled.cols, scaled.rows);
    
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());
    FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), sharedData.getPacked());
    
    DisplayThread display(sharedData, source);
    RetargetThread retarget(sharedData);
    MotionThread motion(sharedData);
    ValidatorThread validator(sharedData);
    
    int targetWidth = static_cast<int>(scaled.cols * widthRatio);
    retarget.setTargetWidth(targetWidth);
    
    display.start();
    retarget.start();
    motion.start();
    // validator.start();
    
    while (display.isRunning()) {
        if (!source.should_process_frame()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        
        if (!source.get_next_frame()) {
            source.reset();
            continue;
        }
        
        cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());
        if (scaled.empty()) continue;
        
        sharedData.incrementFrameCounter();
        
        {
            std::lock_guard<std::mutex> lock(sharedData.getDataMutex());
            sharedData.getInput() = scaled;
            FrameProcessor::convertToGray(scaled, sharedData.getGray());
        }
        
        FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), sharedData.getPacked());
    }
    
    // STOP IN REVERSE ORDER OF START
    motion.stop();      // Stop queuing new work first
    retarget.stop();    // Stop removing seams
    validator.stop();   // Now safe to stop validator
    display.stop();     // Display last

    source.release();   // Then release resources
    
    return 0;
}