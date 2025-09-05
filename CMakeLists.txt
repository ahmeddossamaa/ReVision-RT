cmake_minimum_required(VERSION 3.16)
project(MotionAdaptiveSeamCarving)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build type optimization
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler optimizations for different build types
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG")

# Find dependencies
set(OpenCV_DIR /usr/local/lib/cmake/opencv4)
find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

# Print build information
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "OpenCV version: ${OpenCV_VERSION}")
message(STATUS "OpenCV libs: ${OpenCV_LIBS}")

# Include directories
include_directories(src)
include_directories(${OpenCV_INCLUDE_DIRS})

# Core library - shared components
add_library(seam_carving_core
    src/utils/opencv.cpp
    src/utils/config.cpp
    src/utils/visual.cpp
    src/threads/display.cpp
)

target_link_libraries(seam_carving_core 
    ${OpenCV_LIBS} 
    Threads::Threads
)

# Main executable
add_executable(seam_carving_app
    src/main.cpp
)

target_link_libraries(seam_carving_app seam_carving_core)

# Test executable
add_executable(test_display
    tests/threads/display/test_display.cpp
)

target_link_libraries(test_display seam_carving_core)

# Enable testing AFTER defining test executables
enable_testing()
add_test(NAME DisplayThreadTest COMMAND test_display)

# Custom build targets
add_custom_target(run
    COMMAND seam_carving_app
    DEPENDS seam_carving_app
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

add_custom_target(run_tests
    COMMAND ctest --verbose
    DEPENDS test_display
)

add_custom_target(clean-all
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_BINARY_DIR}
    COMMENT "Removing build directory"
)

# Install configuration
install(TARGETS seam_carving_app DESTINATION bin)
install(FILES config.ini DESTINATION bin)

# Print final info
message(STATUS "")
message(STATUS "Build commands:")
message(STATUS "  make              - Build all targets")
message(STATUS "  make run          - Build and run main application")  
message(STATUS "  make run_tests    - Build and run tests")
message(STATUS "  make clean        - Clean build files")
message(STATUS "  make clean-all    - Remove entire build directory")
message(STATUS "")