# QuizApp: a multiplayer quiz server and its clients, in C++23.
#
#   cmake --preset debug
#   cmake --build --preset debug
#   ctest --preset debug
#
# The first configure downloads Boost and GoogleTest (see
# cmake/QuizDependencies.cmake).
#
# The original Windows-only MFC apps are built instead, on their own, with
# QUIZ_BUILD_MFC (see cmake/QuizMfcApps.cmake).

cmake_minimum_required(VERSION 3.25)

project(QuizApp LANGUAGES CXX)

option(QUIZ_BUILD_MFC "Build the original MFC apps instead (Windows only)" OFF)
if(QUIZ_BUILD_MFC)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuizMfcApps.cmake")
    return()
endif()

option(QUIZ_BUILD_TESTS "Build the tests" ON)
option(QUIZ_SANITIZE "Check for memory errors and undefined behaviour while running" OFF)

# Compiler settings for all of our own code.
add_library(quiz_settings INTERFACE)
target_compile_features(quiz_settings INTERFACE cxx_std_23)
target_include_directories(quiz_settings INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(quiz_settings INTERFACE /W4 /utf-8)
else()
    target_compile_options(quiz_settings INTERFACE -Wall -Wextra -Wpedantic)
endif()
set(CMAKE_CXX_EXTENSIONS OFF)

# Set globally, so that it covers Boost and GoogleTest too.
if(QUIZ_SANITIZE)
    if(MSVC)
        add_compile_options(/fsanitize=address)
    else()
        add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

include(cmake/QuizDependencies.cmake)

add_subdirectory(protocol)
# The game runs on the server, never in a browser.
if(NOT EMSCRIPTEN)
    add_subdirectory(core)
endif()

if(QUIZ_BUILD_TESTS)
    enable_testing()
    add_subdirectory(UnitTests)
endif()
