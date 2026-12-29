# Downloads the third-party code into the build tree, at pinned versions.

include(FetchContent)

# Seconds without any data, before CMake tries a download again.
set(download_timeout 60)

# Boost, headers only.
set(QUIZ_BOOST_DIR ""
    CACHE PATH "Folder that contains Boost's boost/ headers; empty to download them")
if(NOT QUIZ_BOOST_DIR)
    FetchContent_Declare(boost
        URL https://github.com/boostorg/boost/releases/download/boost-1.92.0/boost-1.92.0-b2-nodocs.tar.xz
        URL_HASH SHA256=ea7b982002cc9dfbe59b0b217b206f470dc75f3de0bb2973d844118934d82411
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
        INACTIVITY_TIMEOUT ${download_timeout}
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
        INACTIVITY_TIMEOUT ${download_timeout}
    )
    FetchContent_MakeAvailable(sqlite)
    find_package(Threads REQUIRED)
    add_library(quiz_sqlite STATIC "${sqlite_SOURCE_DIR}/sqlite3.c")
    target_include_directories(quiz_sqlite SYSTEM PUBLIC "${sqlite_SOURCE_DIR}")
    target_compile_definitions(quiz_sqlite PRIVATE SQLITE_OMIT_LOAD_EXTENSION SQLITE_DQS=0)
    target_link_libraries(quiz_sqlite PRIVATE Threads::Threads)
endif()

if(QUIZ_BUILD_TESTS)
    FetchContent_Declare(catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.16.1.tar.gz
        URL_HASH SHA256=d16bd1b8b2364918bd472cb216394acb93bde6784890df0d91bccfb3f28d777d
        DOWNLOAD_EXTRACT_TIMESTAMP OFF
        INACTIVITY_TIMEOUT ${download_timeout}
        SYSTEM
    )
    # Lets failed checks show what is in a std::optional.
    set(CATCH_CONFIG_ENABLE_OPTIONAL_STRINGMAKER ON)
    FetchContent_MakeAvailable(catch2)
    if(EMSCRIPTEN)
        # Catch2 ends a failed test with an exception, and lists its tests in a
        # file, which has to be one on this computer.
        target_compile_options(Catch2 PUBLIC -fexceptions)
        target_link_options(Catch2 PUBLIC -fexceptions -sNODERAWFS=1)
    endif()
endif()
