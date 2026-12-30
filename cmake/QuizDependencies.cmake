# Makes targets of the third-party code. QuizDownloads.cmake has the versions.

include(cmake/QuizDownloads.cmake)

# Boost, headers only.
quiz_fetch_boost(QUIZ_BOOST_DIR)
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
    quiz_fetch_sqlite(QUIZ_SQLITE_DIR)
    find_package(Threads REQUIRED)
    add_library(quiz_sqlite STATIC "${QUIZ_SQLITE_DIR}/sqlite3.c")
    target_include_directories(quiz_sqlite SYSTEM PUBLIC "${QUIZ_SQLITE_DIR}")
    target_compile_definitions(quiz_sqlite PRIVATE SQLITE_OMIT_LOAD_EXTENSION SQLITE_DQS=0)
    target_link_libraries(quiz_sqlite PRIVATE Threads::Threads)

    # CLI11, headers only.
    quiz_fetch_cli11(QUIZ_CLI11_DIR)
    add_library(quiz_cli11 INTERFACE)
    target_include_directories(quiz_cli11 SYSTEM INTERFACE "${QUIZ_CLI11_DIR}/include")
endif()

if(QUIZ_BUILD_TESTS)
    quiz_fetch_catch2(QUIZ_CATCH2_DIR)
    # Lets failed checks show what is in a std::optional.
    set(CATCH_CONFIG_ENABLE_OPTIONAL_STRINGMAKER ON)
    add_subdirectory("${QUIZ_CATCH2_DIR}" catch2 EXCLUDE_FROM_ALL SYSTEM)
    if(EMSCRIPTEN)
        # Catch2 ends a failed test with an exception, and lists its tests in a
        # file, which has to be one on this computer.
        target_compile_options(Catch2 PUBLIC -fexceptions)
        target_link_options(Catch2 PUBLIC -fexceptions -sNODERAWFS=1)
    endif()
endif()
