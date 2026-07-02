cmake_minimum_required(VERSION 3.16)
project(videoanalytics LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)
find_package(nlohmann_json QUIET)

# ZeroMQ (libzmq). Prefer pkg-config, fall back to plain library search.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(ZMQ QUIET libzmq)
endif()
if(NOT ZMQ_FOUND)
    find_path(ZMQ_INCLUDE_DIRS zmq.h)
    find_library(ZMQ_LIBRARIES NAMES zmq libzmq)
endif()
if(NOT ZMQ_LIBRARIES)
    message(FATAL_ERROR "libzmq not found. Install libzmq3-dev (or equivalent).")
endif()

add_library(va_core
    src/config.cpp
    src/camera.cpp
    src/broker.cpp
    src/worker.cpp
    src/gui.cpp
    src/psnr.cpp
    src/detector.cpp
)
target_include_directories(va_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${OpenCV_INCLUDE_DIRS}
    ${ZMQ_INCLUDE_DIRS}
)
target_link_libraries(va_core PUBLIC
    ${OpenCV_LIBS}
    ${ZMQ_LIBRARIES}
    Threads::Threads
)
if(nlohmann_json_FOUND)
    target_link_libraries(va_core PUBLIC nlohmann_json::nlohmann_json)
endif()

add_executable(videoanalytics src/main.cpp)
target_link_libraries(videoanalytics PRIVATE va_core)
