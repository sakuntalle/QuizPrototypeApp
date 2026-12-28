# Downloads the third-party code into the build tree, at pinned versions.

include(FetchContent)

# Boost, headers only.
set(QUIZ_BOOST_DIR ""
    CACHE PATH "Folder that contains Boost's boost/ headers; empty to download them")
if(NOT QUIZ_BOOST_DIR)
    FetchContent_Declare(boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-b2-nodocs.tar.xz
        URL_HASH SHA256=ea7b982002cc9dfbe59b0b217b206f470dc75f3de0bb2973d844118934d82411
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
    )
    FetchContent_MakeAvailable(boost)
    set(QUIZ_BOOST_DIR "${boost_SOURCE_DIR}")
endif()
if(NOT EXISTS "${QUIZ_BOOST_DIR}/boost/version.hpp")
    message(FATAL_ERROR "No Boost headers in ${QUIZ_BOOST_DIR}.")
endif()

add_library(quiz_boost INTERFACE)
target_include_directories(quiz_boost SYSTEM INTERFACE "${QUIZ_BOOST_DIR}")
# Stops Boost from asking MSVC to link libraries that were never built.
target_compile_definitions(quiz_boost INTERFACE BOOST_ALL_NO_LIB)
if(WIN32)
    # Windows 10 or later, which Asio wants to be told.
    target_compile_definitions(quiz_boost INTERFACE _WIN32_WINNT=0x0A00)
    target_link_libraries(quiz_boost INTERFACE ws2_32 mswsock)
endif()

if(NOT EMSCRIPTEN)
    FetchContent_Declare(sqlite
        URL https://sqlite.org/2026/sqlite-amalgamation-3550000.zip
        URL_HASH SHA3_256=d1ae05ff834bde94ce8d795034d3727ea12fae09711b96703539ba580b824214
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
    )
    FetchContent_MakeAvailable(sqlite)
    find_package(Threads REQUIRED)
    add_library(quiz_sqlite STATIC "${sqlite_SOURCE_DIR}/sqlite3.c")
    target_include_directories(quiz_sqlite SYSTEM PUBLIC "${sqlite_SOURCE_DIR}")
    target_compile_definitions(quiz_sqlite PRIVATE SQLITE_OMIT_LOAD_EXTENSION SQLITE_DQS=0)
    target_link_libraries(quiz_sqlite PRIVATE Threads::Threads)
endif()

if(QUIZ_BUILD_TESTS)
    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
        URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
        SYSTEM
    )
    set(INSTALL_GTEST OFF)
    # Use the same MSVC runtime as our own code.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    if(EMSCRIPTEN)
        set(gtest_disable_pthreads ON CACHE BOOL "" FORCE)
    endif()
    FetchContent_MakeAvailable(googletest)
endif()
