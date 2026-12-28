# Where the questions are kept.
add_library(quiz_storage STATIC
    QuestionFile.cpp
    QuestionFile.h
    QuestionStore.h
    SqliteDatabase.cpp
    SqliteDatabase.h
    SqliteQuestionStore.cpp
    SqliteQuestionStore.h
)
target_link_libraries(quiz_storage
    PUBLIC quiz_core quiz_settings
    PRIVATE quiz_sqlite
)
