include(GoogleTest)

function(quiz_add_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE GTest::gmock_main)
    gtest_discover_tests(${name} PROPERTIES TIMEOUT 120)
endfunction()
