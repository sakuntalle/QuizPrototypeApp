# Adds the end-to-end tests to the web build. They start the real server, web
# clients in real browsers, and desktop clients to play against. All of these run
# on this computer and not in a browser, so they need a build with the ordinary
# compiler, which this makes in the folder "desktop" of the web build.

include(ExternalProject)

set(tests_build_type Release)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(tests_build_type Debug)
endif()
set(tests_dir "${PROJECT_BINARY_DIR}/desktop")

# Through make itself, if that is what builds, so that both share the same
# number of parallel jobs.
set(build_command "${CMAKE_COMMAND}" --build "${tests_dir}" --target EndToEndTests)
if(CMAKE_GENERATOR MATCHES "Makefiles")
    set(build_command "$(MAKE)" EndToEndTests)
endif()

ExternalProject_Add(quiz_web_tests
    SOURCE_DIR "${PROJECT_SOURCE_DIR}"
    BINARY_DIR "${tests_dir}"
    PREFIX "${tests_dir}/web-build"
    CMAKE_ARGS
        "-DCMAKE_BUILD_TYPE=${tests_build_type}"
        "-DCMAKE_MAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
        "-DQUIZ_WEB_CLIENT=$<TARGET_FILE_DIR:quiz_client>"
        # Already downloaded and checked by this build.
        "-DQUIZ_BOOST_DIR=${QUIZ_BOOST_DIR}"
        "-DFETCHCONTENT_SOURCE_DIR_CATCH2=${catch2_SOURCE_DIR}"
    BUILD_COMMAND ${build_command}
    BUILD_ALWAYS TRUE
    INSTALL_COMMAND ""
    DEPENDS quiz_client
)

# Lets this build's ctest run them.
file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/WebTests.cmake" @ONLY CONTENT [[
if(EXISTS "@tests_dir@/tests/e2e/CTestTestfile.cmake")
    include("@tests_dir@/tests/e2e/CTestTestfile.cmake")
else()
    add_test(EndToEndTests_NOT_BUILT EndToEndTests_NOT_BUILT)
endif()
]])
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES "${CMAKE_CURRENT_BINARY_DIR}/WebTests.cmake")
