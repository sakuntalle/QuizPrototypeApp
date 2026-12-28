include(GoogleTest)

function(quiz_add_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE GTest::gmock_main)
    gtest_discover_tests(${name} PROPERTIES TIMEOUT 120)
endfunction()

# For tests that use Qt, which has to be running before they start.
function(quiz_add_qt_test name)
    add_executable(${name} ${ARGN} "${PROJECT_SOURCE_DIR}/cmake/QuizQtTestMain.cpp")
    target_link_libraries(${name} PRIVATE GTest::gmock Qt6::Gui Qt6::Test)
    # Listed when the tests run, because on Windows that needs Qt's DLLs in the PATH.
    gtest_discover_tests(${name} DISCOVERY_MODE PRE_TEST NO_PRETTY_VALUES PROPERTIES TIMEOUT 120)
endfunction()
