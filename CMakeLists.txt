cmake_minimum_required(VERSION 3.16)
project(svgpp2 VERSION 0.1.0 LANGUAGES CXX)

add_library(svgpp2 INTERFACE)
add_library(svgpp2::svgpp2 ALIAS svgpp2)
target_include_directories(svgpp2 INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(svgpp2 INTERFACE cxx_std_17)

option(SVGPP2_BUILD_EXAMPLES "Build examples" ON)
option(SVGPP2_BUILD_TESTS    "Build tests"    ON)

if(SVGPP2_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(SVGPP2_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
