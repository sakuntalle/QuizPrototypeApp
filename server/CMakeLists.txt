# A library, so the tests can run the server inside their own process.
add_library(quiz_server_lib STATIC
    GameServer.cpp
    GameServer.h
    Options.cpp
    Options.h
    Session.cpp
    Session.h
    WebFiles.cpp
    WebFiles.h
    WebRequests.cpp
    WebRequests.h
)
target_link_libraries(quiz_server_lib PUBLIC quiz_boost quiz_cli11 quiz_core quiz_settings)

add_executable(quiz_server main.cpp)
target_link_libraries(quiz_server PRIVATE quiz_server_lib quiz_storage)
