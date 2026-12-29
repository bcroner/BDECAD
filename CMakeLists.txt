cmake_minimum_required(VERSION 3.16)
project(BDECAD LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

foreach(TARGET_NAME bdecad_pilot bdecad_cli)
    if(TARGET_NAME STREQUAL "bdecad_pilot")
        add_executable(${TARGET_NAME} src/bdecad_pilot.cpp)
    else()
        add_executable(${TARGET_NAME} src/bdecad_cli.cpp)
    endif()

    target_include_directories(${TARGET_NAME} PRIVATE include)

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/include/media_db.hpp")
        target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/include")
        target_sources(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/src/igdc_engine.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/third_party/libsais/libsais.c")
        target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../BriansDB/third_party/libsais")
        target_compile_definitions(${TARGET_NAME} PRIVATE BDECAD_HAS_BRIANSDB=1)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../SLAM/include")
        target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../SLAM/include")
        target_compile_definitions(${TARGET_NAME} PRIVATE BDECAD_HAS_SLAM=1)
    endif()

    if(MSVC)
        target_compile_options(${TARGET_NAME} PRIVATE /O2 /W4)
    else()
        target_compile_options(${TARGET_NAME} PRIVATE -O3 -Wall -Wextra)
    endif()
endforeach()

foreach(SCI_TEST test_cad_ddg_math test_cad_physics_fea test_cad_chemistry_materials test_halide_3sat_verifier test_group12_crystal_manifold test_group12_crystal_fea)
    add_executable(${SCI_TEST} tests/${SCI_TEST}.cpp)
    target_include_directories(${SCI_TEST} PRIVATE include)
endforeach()
