# The server, played by scripted clients over real connections.
quiz_add_test(ServerTests
    Server/ConnectionTests.cpp
    Server/GameTests.cpp
    Server/RunningServer.h
    Server/TestClient.cpp
    Server/TestClient.h
)
target_link_libraries(ServerTests PRIVATE quiz_server_lib)

# The client's real screens, clicked and typed into, against the real server.
if(TARGET quiz_client_ui)
    quiz_add_qt_test(DesktopClientTests
        Client/DesktopClient.cpp
        Client/DesktopClient.h
        Client/DesktopGameTests.cpp
        Client/ServerProcess.cpp
        Client/ServerProcess.h
    )
    target_link_libraries(DesktopClientTests PRIVATE quiz_client_ui quiz_client_uiplugin)
    target_compile_definitions(DesktopClientTests PRIVATE QUIZ_SERVER_PROGRAM="$<TARGET_FILE:quiz_server>")
    add_dependencies(DesktopClientTests quiz_server)
endif()
