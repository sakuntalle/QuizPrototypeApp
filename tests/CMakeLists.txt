# The web build makes another build, only for the end-to-end tests with its
# client. See cmake/QuizWebTests.cmake.
if(QUIZ_WEB_CLIENT)
    add_subdirectory(e2e)
    return()
endif()

quiz_add_test(ProtocolTests
    MessageText.h
    Printing.h
    protocol/BadInputTests.cpp
    protocol/MessagesTests.cpp
)
target_link_libraries(ProtocolTests PRIVATE quiz_protocol)

# The rest needs the server's code, which isn't built for the browser.
if(EMSCRIPTEN)
    if(QUIZ_BUILD_CLIENT)
        include("${PROJECT_SOURCE_DIR}/cmake/QuizWebTests.cmake")
    endif()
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
    server/WebClientTests.cpp
)
target_link_libraries(ServerTests PRIVATE quiz_server_lib)

if(QUIZ_BUILD_CLIENT)
    add_subdirectory(e2e)
endif()
