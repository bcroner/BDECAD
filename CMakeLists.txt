cmake_minimum_required(VERSION 3.16)
project(BDECAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(bdecad_pilot src/bdecad_pilot.cpp)
target_include_directories(bdecad_pilot PRIVATE include)

# Automatically link sibling bcroner/BriansDB and bcroner/SLAM repositories when cloned in workspace
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/include/media_db.hpp")
    message(STATUS "Linking BriansDB Multimodal 1-Bit / 4D Engine")
    target_include_directories(bdecad_pilot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/include")
    target_sources(bdecad_pilot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/src/igdc_engine.cpp")
    target_compile_definitions(bdecad_pilot PRIVATE BDECAD_HAS_BRIANSDB=1)
endif()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../SLAM/include")
    message(STATUS "Linking SLAM Encyclopedic Text Search Engine")
    target_include_directories(bdecad_pilot PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../SLAM/include")
    target_compile_definitions(bdecad_pilot PRIVATE BDECAD_HAS_SLAM=1)
endif()

if(MSVC)
    target_compile_options(bdecad_pilot PRIVATE /O2 /W4)
else()
    target_compile_options(bdecad_pilot PRIVATE -O3 -Wall -Wextra)
endif()
