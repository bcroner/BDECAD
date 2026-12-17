cmake_minimum_required(VERSION 3.16)
project(BDECAD LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(bdecad_pilot src/bdecad_pilot.cpp)
target_include_directories(bdecad_pilot PRIVATE include)
if(MSVC)
    target_compile_options(bdecad_pilot PRIVATE /O2 /W4)
else()
    target_compile_options(bdecad_pilot PRIVATE -O3 -Wall -Wextra)
endif()
