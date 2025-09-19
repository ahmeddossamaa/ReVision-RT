#include "appRunner.hpp"
#include "../core/data.hpp"
#include "../threads/display.hpp"
#include "../threads/retarget.hpp"
#include "../utils/frameProcessor.hpp"
#include "../algorithms/sobel.hpp"
#include "../algorithms/energyFuser.hpp"
#include "../utils/opencv.hpp"
#include "../utils/logger.hpp"
#include <iostream>
#include <thread>

int AppRunner::run(std::unique_ptr<OutputController> controller, bool isCamera, const float widthRatio, const std::string& videoPath) {
    if (!controller) return 1;
    
    OpenCV source;
    if (isCamera) {
        if (!source.init_camera(0)) return 1;  // Use existing method
    } else {
        if (!source.init_video(videoPath)) return 1;  // Use existing method
    }
    
    if (!source.get_next_frame()) return 1;  // Use existing method
    
    cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());  // Use existing method
    if (scaled.empty()) return 1;
    
    SharedData sharedData;
    sharedData.allocate(scaled.cols, scaled.rows);
    sharedData.getInput() = scaled;
    
    FrameProcessor::convertToGray(scaled, sharedData.getGray());
    
    Sobel::calculateSobelEnergy(sharedData.getGray(), sharedData.getPixels());
    EnergyFuser::fuseEnergy(sharedData.getPixels(), scaled.cols, scaled.rows);
    
    FrameProcessor::buildCoordMaps(scaled.size(), sharedData.getMapX(), sharedData.getMapY());
    FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), sharedData.getPacked());
    
    DisplayThread display(sharedData, source, std::move(controller));
    RetargetThread retarget(sharedData);

    // In videoTest.cpp after creating retarget thread
    float targetRatio = widthRatio; // This comes from command line
    int originalWidth = scaled.cols;
    int targetWidth = static_cast<int>(originalWidth * targetRatio);
    retarget.setTargetWidth(targetWidth);
    
    display.start();
    retarget.start();
    
    while (display.isRunning()) {
        if (!source.should_process_frame()) {  // Use existing method
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
            continue;
        }
        
        if (!source.get_next_frame()) break;  // Use existing method
        
        cv::Mat scaled = FrameProcessor::scaleFrame(source.get_current_frame());  // Use existing method
        if (scaled.empty()) continue;
        
        sharedData.getInput() = scaled;
        FrameProcessor::convertToGray(scaled, sharedData.getGray());
        FrameProcessor::remapFrame(scaled, sharedData.getMapX(), sharedData.getMapY(), sharedData.getPacked());
    }
    
    display.stop();
    retarget.stop();
    return 0;
}