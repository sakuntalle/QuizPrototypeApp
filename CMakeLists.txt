# QuizApp: a multiplayer quiz server and its clients, in C++23.
#
#   cmake --preset debug
#   cmake --build --preset debug
#   ctest --preset debug
#
# The first configure downloads Boost, SQLite and GoogleTest (see
# cmake/QuizDependencies.cmake).

cmake_minimum_required(VERSION 3.25)

project(QuizApp LANGUAGES CXX)

option(QUIZ_BUILD_CLIENT "Build the client, which needs Qt 6" ON)
option(QUIZ_BUILD_TESTS "Build the tests" ON)
set(QUIZ_WEB_CLIENT ""
    CACHE PATH "Folder with the web client, from an Emscripten build, to test it together with this build; empty to test only the desktop client")
set(QUIZ_SANITIZE ""
    CACHE STRING "Checks to run the code with: address,undefined or thread; empty for none")

# Compiler settings for all of our own code.
add_library(quiz_settings INTERFACE)
target_compile_features(quiz_settings INTERFACE cxx_std_23)
target_include_directories(quiz_settings INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")
if(MSVC)
    target_compile_options(quiz_settings INTERFACE /W4 /utf-8 /bigobj)
else()
    target_compile_options(quiz_settings INTERFACE -Wall -Wextra -Wpedantic)
endif()
set(CMAKE_CXX_EXTENSIONS OFF)

# Set globally, so that it covers the third-party code too.
if(QUIZ_SANITIZE)
    if(MSVC)
        add_compile_options("/fsanitize=${QUIZ_SANITIZE}")
    else()
        add_compile_options("-fsanitize=${QUIZ_SANITIZE}" -fno-sanitize-recover=all -fno-omit-frame-pointer)
        add_link_options("-fsanitize=${QUIZ_SANITIZE}")
    endif()
endif()

if(NOT EMSCRIPTEN)
    enable_language(C) # for SQLite
endif()
include(cmake/QuizDependencies.cmake)
if(QUIZ_BUILD_CLIENT)
    include(cmake/QuizQt.cmake)
endif()

add_subdirectory(protocol)
# The rest is only for the server, which never runs in a browser.
if(NOT EMSCRIPTEN)
    add_subdirectory(core)
    add_subdirectory(storage)
    add_subdirectory(server)
endif()
if(QUIZ_BUILD_CLIENT)
    add_subdirectory(client)
endif()

if(QUIZ_BUILD_TESTS)
    enable_testing()
    include(cmake/QuizTests.cmake)
    add_subdirectory(tests)
endif()
