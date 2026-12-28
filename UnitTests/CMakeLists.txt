include(GoogleTest)

function(quiz_add_unit_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE GTest::gmock_main)
    gtest_discover_tests(${name})
endfunction()

quiz_add_unit_test(ProtocolTests
    Protocol/BadInputTests.cpp
    Protocol/MessagesTests.cpp
)
target_link_libraries(ProtocolTests PRIVATE quiz_protocol)

if(TARGET quiz_core)
    quiz_add_unit_test(CoreTests
        Core/GameHubTests.cpp
        Core/MatchmakerTests.cpp
        Core/QuestionTests.cpp
    )
    target_link_libraries(CoreTests PRIVATE quiz_core)
endif()
