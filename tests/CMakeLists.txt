quiz_add_test(ProtocolTests
    protocol/BadInputTests.cpp
    protocol/MessagesTests.cpp
)
target_link_libraries(ProtocolTests PRIVATE quiz_protocol)

# The rest needs the server's code, which isn't built for the browser.
if(EMSCRIPTEN)
    return()
endif()

quiz_add_test(CoreTests
    core/GameHubTests.cpp
    core/MatchmakerTests.cpp
    core/QuestionTests.cpp
)
target_link_libraries(CoreTests PRIVATE quiz_core)

quiz_add_test(StorageTests
    storage/QuestionFileTests.cpp
    storage/SqliteQuestionStoreTests.cpp
)
target_link_libraries(StorageTests PRIVATE quiz_storage)
target_compile_definitions(StorageTests PRIVATE
    QUIZ_QUESTIONS_FILE="${PROJECT_SOURCE_DIR}/storage/SampleQuestions.txt")

# Includes games played by scripted clients over real connections.
quiz_add_test(ServerTests
    server/ConnectionTests.cpp
    server/GameTests.cpp
    server/OptionsTests.cpp
    server/RunningServer.h
    server/TestClient.cpp
    server/TestClient.h
)
target_link_libraries(ServerTests PRIVATE quiz_server_lib)

if(TARGET quiz_client_ui)
    quiz_add_qt_test(ClientTests
        client/FakeServer.h
        client/GameClientTests.cpp
    )
    target_link_libraries(ClientTests PRIVATE quiz_client_ui)

    # Whole games, with the clients' real screens and the real server.
    quiz_add_qt_test(EndToEndTests
        e2e/ConnectionTests.cpp
        e2e/DesktopClient.cpp
        e2e/DesktopClient.h
        e2e/GameTests.cpp
        e2e/Player.cpp
        e2e/Player.h
        e2e/ServerProcess.cpp
        e2e/ServerProcess.h
        e2e/WebClient.cpp
        e2e/WebClient.h
    )
    target_link_libraries(EndToEndTests PRIVATE quiz_client_ui quiz_client_uiplugin Qt6::QuickTest)
    if(QUIZ_WEB_CLIENT)
        find_program(QUIZ_NODE node REQUIRED)
        if(NOT EXISTS "${QUIZ_WEB_CLIENT}/index.html")
            message(FATAL_ERROR "No web client in ${QUIZ_WEB_CLIENT}.")
        endif()
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/e2e/web/node_modules/playwright")
            message(FATAL_ERROR "Testing the web client needs Playwright. Run \"npm ci\" in tests/e2e/web.")
        endif()
    endif()
    target_compile_definitions(EndToEndTests PRIVATE
        QUIZ_NODE="${QUIZ_NODE}"
        QUIZ_SERVER_PROGRAM="$<TARGET_FILE:quiz_server>"
        QUIZ_WEB_CLIENT="${QUIZ_WEB_CLIENT}"
        QUIZ_WEB_PLAYER="${CMAKE_CURRENT_SOURCE_DIR}/e2e/web/player.mjs"
    )
    add_dependencies(EndToEndTests quiz_server)
endif()
