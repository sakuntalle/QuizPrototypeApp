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

    # The client's real screens, clicked and typed into, against the real server.
    quiz_add_qt_test(EndToEndTests
        e2e/DesktopClient.cpp
        e2e/DesktopClient.h
        e2e/DesktopGameTests.cpp
        e2e/ServerProcess.cpp
        e2e/ServerProcess.h
    )
    target_link_libraries(EndToEndTests PRIVATE quiz_client_ui quiz_client_uiplugin Qt6::QuickTest)
    target_compile_definitions(EndToEndTests PRIVATE QUIZ_SERVER_PROGRAM="$<TARGET_FILE:quiz_server>")
    add_dependencies(EndToEndTests quiz_server)
endif()
