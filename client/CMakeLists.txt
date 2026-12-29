# A library, so the tests can use the same screens as the app.
qt_add_library(quiz_client_ui STATIC)
set_source_files_properties(Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(quiz_client_ui
    URI Quiz
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/Quiz"
    SOURCES
        GameClient.cpp
        GameClient.h
    QML_FILES
        ConnectPage.qml
        GamePage.qml
        Main.qml
        OptionButton.qml
        QuizButton.qml
        QuizField.qml
        QuizText.qml
        Theme.qml
        WaitingPage.qml
)
# Qt's generated code includes GameClient.h without a folder.
target_include_directories(quiz_client_ui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(quiz_client_ui
    PUBLIC Qt6::Quick Qt6::WebSockets quiz_protocol quiz_settings
)

if(MSVC)
    # "Unreachable code", in the C++ files that Qt generates from the QML files.
    get_target_property(generated quiz_client_ui SOURCES)
    list(FILTER generated INCLUDE REGEX "/qmlcache/.*\\.cpp$")
    set_source_files_properties(${generated} PROPERTIES COMPILE_OPTIONS /wd4702)
endif()

qt_add_executable(quiz_client main.cpp)
set_target_properties(quiz_client PROPERTIES
    MACOSX_BUNDLE ON
    WIN32_EXECUTABLE ON
)
target_link_libraries(quiz_client PRIVATE quiz_client_ui quiz_client_uiplugin)

if(WIN32)
    # Puts the parts of Qt that it uses next to it. Programs on Windows can't
    # remember where their DLLs are, as they do on macOS and Linux.
    add_custom_command(TARGET quiz_client POST_BUILD
        COMMAND "${QUIZ_QT_DIR}/bin/windeployqt.exe" --verbose 0 --no-translations --no-compiler-runtime
            --qmldir "${CMAKE_CURRENT_SOURCE_DIR}" "$<TARGET_FILE:quiz_client>"
        VERBATIM)
endif()

if(EMSCRIPTEN)
    target_sources(quiz_client PRIVATE WebPage.cpp WebPage.h)
    # Everything that a web server has to offer, except for quiz_client.html,
    # Qt's own page. Ours is index.html.
    set_target_properties(quiz_client PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/site")
    configure_file(web/index.html site/index.html COPYONLY)
    if(QUIZ_SANITIZE)
        # With checks, Emscripten ends programs when main() returns. For Qt that
        # is right after the start.
        target_link_options(quiz_client PRIVATE -sEXIT_RUNTIME=0)
    endif()
endif()
