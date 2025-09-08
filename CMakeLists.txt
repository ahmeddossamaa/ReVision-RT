cmake_minimum_required(VERSION 3.16)
project(SeamCarvingTests)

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
    src/algorithms/seam_carving.cpp
    src/algorithms/sobel.cpp
    src/algorithms/energy_fuser.cpp

    src/core/data.cpp

    src/output/controllers.cpp

    src/threads/display.cpp
    src/threads/retarget.cpp

    src/utils/opencv.cpp
    src/utils/config.cpp
    src/utils/visual.cpp
    src/utils/frame_utils.cpp
)

target_link_libraries(seam_carving_core 
    ${OpenCV_LIBS} 
    Threads::Threads
)

# Test executables
add_executable(camera_test tests/camera_test.cpp)
target_link_libraries(camera_test seam_carving_core)

add_executable(video_test tests/video_test.cpp)
target_link_libraries(video_test seam_carving_core)

# Build targets
add_custom_target(test_camera
    COMMAND camera_test
    DEPENDS camera_test
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running camera test"
)

add_custom_target(test_video
    COMMAND video_test
    DEPENDS video_test
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running video test (searches data/ folder)"
)

add_custom_target(test_video_file
    COMMAND echo "Usage: ./video_test path/to/video.mp4"
    COMMENT "Run video test with specific file"
)

# Print usage info
message(STATUS "")
message(STATUS "Usage:")
message(STATUS "  make test_camera           - Test with camera")
message(STATUS "  make test_video            - Test with videos in data/ folder")
message(STATUS "  ./video_test video.mp4     - Test specific video file")
message(STATUS "")