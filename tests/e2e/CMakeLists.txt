# The tests of the clients, with their real screens and the real server. The
# desktop builds run them with the desktop client. The web builds run the same
# ones with the web client, and also play games between the two.
add_executable(EndToEndTests
    "${PROJECT_SOURCE_DIR}/cmake/QuizQtTestMain.cpp"
    ConnectionTests.cpp
    DesktopClient.cpp
    DesktopClient.h
    FakeServer.h
    GameTests.cpp
    Player.cpp
    Player.h
    ServerProcess.cpp
    ServerProcess.h
    WebClient.cpp
    WebClient.h
)
target_link_libraries(EndToEndTests PRIVATE
    Catch2::Catch2 Qt6::Gui Qt6::Test quiz_client_ui quiz_client_uiplugin Qt6::QuickTest)
add_dependencies(EndToEndTests quiz_server)
# Not in the folder of the client. On Windows that one has a copy of Qt with only
# the parts that the client needs, and the tests need others.
set_target_properties(EndToEndTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

if(QUIZ_WEB_CLIENT)
    # The browsers are downloaded when these tests are built, not before.
    quiz_node_program(QUIZ_NODE)
    set(browsers_stamp "${CMAKE_CURRENT_BINARY_DIR}/browsers.stamp")
    if(NOT EXISTS "${QUIZ_BROWSERS_DIR}")
        file(REMOVE "${browsers_stamp}")
    endif()
    add_custom_command(OUTPUT "${browsers_stamp}"
        COMMAND "${CMAKE_COMMAND}"
            "-DCMAKE_HOST_SYSTEM_NAME=${CMAKE_HOST_SYSTEM_NAME}"
            "-DCMAKE_HOST_SYSTEM_PROCESSOR=${CMAKE_HOST_SYSTEM_PROCESSOR}"
            "-DQUIZ_STAMP=${browsers_stamp}"
            -P "${PROJECT_SOURCE_DIR}/cmake/QuizFetchBrowsers.cmake"
        DEPENDS
            "${PROJECT_SOURCE_DIR}/cmake/QuizDownloads.cmake"
            "${PROJECT_SOURCE_DIR}/cmake/QuizFetchBrowsers.cmake"
        COMMENT "Getting the browsers for the tests"
        VERBATIM)
    add_custom_target(quiz_test_browsers DEPENDS "${browsers_stamp}")
    add_dependencies(EndToEndTests quiz_test_browsers)
endif()

target_compile_definitions(EndToEndTests PRIVATE
    QUIZ_BROWSERS_DIR="${QUIZ_BROWSERS_DIR}"
    QUIZ_NODE="${QUIZ_NODE}"
    QUIZ_PLAYWRIGHT_DIR="${QUIZ_PLAYWRIGHT_DIR}"
    QUIZ_SERVER_PROGRAM="$<TARGET_FILE:quiz_server>"
    QUIZ_WEB_CLIENT="${QUIZ_WEB_CLIENT}"
    QUIZ_WEB_PLAYER="${CMAKE_CURRENT_SOURCE_DIR}/web/player.mjs"
)

if(QUIZ_WEB_CLIENT)
    quiz_discover_tests_with_clients(EndToEndTests "~[two-players]" web "Web")
    quiz_discover_tests_with_clients(EndToEndTests "[two-players]" web-web "Web and web")
    quiz_discover_tests_with_clients(EndToEndTests "[two-players]" desktop-web "Desktop and web")
    quiz_discover_tests_with_clients(EndToEndTests "[two-players]" web-desktop "Web and desktop")
else()
    quiz_discover_tests_with_clients(EndToEndTests "~[two-players]" desktop "Desktop")
    quiz_discover_tests_with_clients(EndToEndTests "[two-players]" desktop-desktop "Desktop and desktop")
endif()
