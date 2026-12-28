# The messages shared by the clients (desktop and web) and the server.
add_library(quiz_protocol STATIC
    BoostJson.cpp
    Messages.cpp
    Messages.h
)
target_link_libraries(quiz_protocol
    PUBLIC quiz_settings
    PRIVATE quiz_boost
)
