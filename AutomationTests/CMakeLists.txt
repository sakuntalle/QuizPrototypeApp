# The server, played by scripted clients over real connections.
quiz_add_test(ServerTests
    Server/ConnectionTests.cpp
    Server/GameTests.cpp
    Server/RunningServer.h
    Server/TestClient.cpp
    Server/TestClient.h
)
target_link_libraries(ServerTests PRIVATE quiz_server_lib)
