cmake_minimum_required(VERSION 3.16)
project(SeamCarvingSystem)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find dependencies
find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

# Include directories
include_directories(src)
include_directories(${OpenCV_INCLUDE_DIRS})

# Core library
add_library(seam_carving_core
    # Algorithms
    src/algorithms/energyFuser.cpp
    src/algorithms/motionFusion.cpp
    src/algorithms/motionFusion.cpp
    src/algorithms/motionParameters.cpp
    src/algorithms/motionStatistics.cpp
    src/algorithms/seamCarving.cpp
    src/algorithms/sobel.cpp
    # Core data structures
    src/core/data.cpp
    # Output display
    src/output/displayManager.cpp
    # Threading
    src/threads/carver.cpp
    src/threads/display.cpp
    src/threads/motion.cpp
    src/threads/retarget.cpp
    src/threads/validator.cpp
    # Utilities
    src/utils/appRunner.cpp
    src/utils/config.cpp
    src/utils/fpsTracker.cpp
    src/utils/frameProcessor.cpp
    src/utils/logger.cpp
    src/utils/opencv.cpp
    src/utils/parameterManager.cpp
    src/utils/visual.cpp
    src/seamCarvingApp.cpp
    src/main.cpp
)

target_link_libraries(seam_carving_core 
    ${OpenCV_LIBS} 
    Threads::Threads
)

# Main application
add_executable(seamCarvingApp src/main.cpp)
target_link_libraries(seamCarvingApp seam_carving_core)

# Test executables
add_executable(cameraTest tests/cameraTest.cpp)
target_link_libraries(cameraTest seam_carving_core)

add_executable(videoTest tests/videoTest.cpp)
target_link_libraries(videoTest seam_carving_core)

# Batch processor
add_executable(batchProcessor tests/batchProcessor.cpp)
target_link_libraries(batchProcessor seam_carving_core)

# Build targets
add_custom_target(run_app
    COMMAND seamCarvingApp
    DEPENDS seamCarvingApp
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running main seam carving application"
)

add_custom_target(test_camera
    COMMAND cameraTest
    DEPENDS cameraTest
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running camera test"
)

add_custom_target(test_video
    COMMAND videoTest
    DEPENDS videoTest
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running video test (searches data/ folder)"
)

add_custom_target(batch_process
    COMMAND batchProcessor
    DEPENDS batchProcessor
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running batch processor (no display, outputs to output/)"
)

# Print usage info
message(STATUS "")
message(STATUS "Build Targets:")
message(STATUS "  make seamCarvingApp        - Build main application")
message(STATUS "  make cameraTest            - Build camera test")
message(STATUS "  make videoTest             - Build video test")
message(STATUS "  make batchProcessor        - Build batch processor")
message(STATUS "")
message(STATUS "Run Targets:")
message(STATUS "  make run_app               - Run main application")
message(STATUS "  make test_camera           - Test with camera")
message(STATUS "  make test_video            - Test with videos in data/ folder")
message(STATUS "  make batch_process         - Batch process videos (no display)")
message(STATUS "")
message(STATUS "Direct Usage:")
message(STATUS "  ./seamCarvingApp           - Main app with camera")
message(STATUS "  ./cameraTest               - Camera test")
message(STATUS "  ./videoTest                - Auto-find videos in data/")
message(STATUS "  ./videoTest video.mp4 0.3  - Test specific video with 30% width")
message(STATUS "  ./batchProcessor           - Process all videos in data/")
message(STATUS "  ./batchProcessor 0.3       - Process all videos, 30% width")
message(STATUS "  ./batchProcessor vid.mp4 0.5 - Process single video, 50% width")
message(STATUS "")