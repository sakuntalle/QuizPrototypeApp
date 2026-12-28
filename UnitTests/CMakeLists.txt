quiz_add_test(ProtocolTests
    Protocol/BadInputTests.cpp
    Protocol/MessagesTests.cpp
)
target_link_libraries(ProtocolTests PRIVATE quiz_protocol)

if(TARGET quiz_core)
    quiz_add_test(CoreTests
        Core/GameHubTests.cpp
        Core/MatchmakerTests.cpp
        Core/QuestionTests.cpp
    )
    target_link_libraries(CoreTests PRIVATE quiz_core)
endif()

if(TARGET quiz_storage)
    quiz_add_test(StorageTests
        Storage/QuestionFileTests.cpp
        Storage/SqliteQuestionStoreTests.cpp
    )
    target_link_libraries(StorageTests PRIVATE quiz_storage)
    target_compile_definitions(StorageTests PRIVATE
        QUIZ_QUESTIONS_FILE="${PROJECT_SOURCE_DIR}/storage/SampleQuestions.txt")
endif()

if(TARGET quiz_server_lib)
    quiz_add_test(ServerUnitTests
        Server/OptionsTests.cpp
    )
    target_link_libraries(ServerUnitTests PRIVATE quiz_server_lib)
endif()

if(TARGET quiz_client_ui AND NOT EMSCRIPTEN)
    quiz_add_qt_test(ClientTests
        Client/FakeServer.h
        Client/GameClientTests.cpp
    )
    target_link_libraries(ClientTests PRIVATE quiz_client_ui)
endif()
