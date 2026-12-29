# The game itself: no networking, threads, storage or UI.
add_library(quiz_core STATIC
    GameHub.cpp
    GameHub.h
    Ids.h
    Lobby.cpp
    Lobby.h
    Matchmaker.cpp
    Matchmaker.h
    Question.cpp
    Question.h
)
target_link_libraries(quiz_core PUBLIC quiz_protocol quiz_settings)
