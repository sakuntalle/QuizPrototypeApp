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
        Theme.qml
        WaitingPage.qml
)
# Qt's generated code includes GameClient.h without a folder.
target_include_directories(quiz_client_ui PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(quiz_client_ui
    PUBLIC Qt6::Quick Qt6::WebSockets quiz_protocol quiz_settings
)

qt_add_executable(quiz_client main.cpp)
set_target_properties(quiz_client PROPERTIES
    MACOSX_BUNDLE ON
    WIN32_EXECUTABLE ON
)
target_link_libraries(quiz_client PRIVATE quiz_client_ui quiz_client_uiplugin)
