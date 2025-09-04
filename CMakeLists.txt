cmake_minimum_required(VERSION 3.16)
project(MotionAdaptiveSeamCarving)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenCV in custom location
set(OpenCV_DIR /usr/local/lib/cmake/opencv4)
find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

include_directories(src)
include_directories(${OpenCV_INCLUDE_DIRS})

add_executable(seam_carving 
    src/main.cpp
    src/utils/opencv.cpp
    src/threads/display.cpp
    tests/threads/display/test_display.cpp
)

target_link_libraries(seam_carving 
    ${OpenCV_LIBS} 
    Threads::Threads
)