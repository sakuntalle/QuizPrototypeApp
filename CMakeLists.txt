# QuizApp: a multiplayer quiz server and its clients, in C++23.
#
#   cmake --workflow --preset desktop-binaries-debug
#   ctest --preset desktop-binaries-debug
#
# The first configure downloads Qt (see cmake/QuizDownloads.cmake), and Boost,
# SQLite and Catch2 (see cmake/QuizDependencies.cmake).

cmake_minimum_required(VERSION 3.25)

project(QuizApp LANGUAGES CXX)

option(QUIZ_BUILD_CLIENT "Build the client" ON)
option(QUIZ_BUILD_TESTS "Build the tests" ON)
set(QUIZ_WEB_CLIENT ""
    CACHE PATH "Set by the web build, when it builds the end-to-end tests of its client: the folder with that client")
mark_as_advanced(QUIZ_WEB_CLIENT)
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

if(NOT EMSCRIPTEN)
    enable_language(C) # for SQLite
endif()

# Set globally, so that it covers the third-party code too.
if(QUIZ_SANITIZE)
    if(MSVC)
        if(NOT QUIZ_SANITIZE MATCHES "address")
            message(FATAL_ERROR "Visual Studio's compiler can only check for memory errors, not \"${QUIZ_SANITIZE}\".")
        endif()
        message(STATUS "Checking only for memory errors, as Visual Studio's compiler has no other checks")
        add_compile_options(/fsanitize=address)
        # These don't work together with the checks.
        string(REGEX REPLACE "[/-]RTC[1csu]+" "" CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG}")
        string(REGEX REPLACE "[/-]RTC[1csu]+" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        string(REGEX REPLACE "/INCREMENTAL(:YES)?" "/INCREMENTAL:NO" CMAKE_EXE_LINKER_FLAGS_DEBUG "${CMAKE_EXE_LINKER_FLAGS_DEBUG}")
        # Checks inside strings and vectors need every library to have them, and
        # the downloaded Qt doesn't.
        add_compile_definitions(_DISABLE_STL_ANNOTATION)
    else()
        add_compile_options("-fsanitize=${QUIZ_SANITIZE}" -fno-sanitize-recover=all -fno-omit-frame-pointer)
        add_link_options("-fsanitize=${QUIZ_SANITIZE}")
        if(EMSCRIPTEN)
            # The checks need far more memory than a program usually gets.
            add_link_options(-sALLOW_MEMORY_GROWTH)
        endif()
    endif()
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
