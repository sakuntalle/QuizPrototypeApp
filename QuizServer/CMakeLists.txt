set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/QuizServer")
set(COMM_DIR "${PROJECT_SOURCE_DIR}/CommLayer")
set(DB_DIR "${PROJECT_SOURCE_DIR}/DatabaseLayer")
set(SQLITE_DIR "${QUIZ_EXTERNAL_DIR}/Sqlite")

# The CommLayer and DatabaseLayer sources include this app's stdafx.h (MFC)
# and GamesManager.h, so they are compiled into the app, not into a library.
add_executable(QuizServer WIN32
    ${APP_DIR}/GamesManager.cpp
    ${APP_DIR}/GamesManager.h
    ${APP_DIR}/QuizServer.cpp
    ${APP_DIR}/QuizServer.h
    ${APP_DIR}/QuizServerDlg.cpp
    ${APP_DIR}/QuizServerDlg.h
    ${APP_DIR}/resource.h
    ${APP_DIR}/stdafx.h
    ${APP_DIR}/targetver.h
    ${APP_DIR}/QuizServer.rc

    ${COMM_DIR}/source/CommBase.cpp
    ${COMM_DIR}/source/CommHandler.cpp
    ${COMM_DIR}/source/CommMessageBase.cpp
    ${COMM_DIR}/source/CommMessageFactory.cpp
    ${COMM_DIR}/source/CommObserver.cpp
    ${COMM_DIR}/source/CommServer.cpp
    ${COMM_DIR}/source/CommSession.cpp
    ${COMM_DIR}/source/LoginMessage.cpp
    ${COMM_DIR}/source/SendQuestionMessage.cpp
    ${COMM_DIR}/source/StartInitMessage.cpp
    ${COMM_DIR}/include/CommBase.h
    ${COMM_DIR}/include/CommHandler.h
    ${COMM_DIR}/include/CommHandlerHelpers.h
    ${COMM_DIR}/include/CommMessageBase.h
    ${COMM_DIR}/include/CommMessageFactory.h
    ${COMM_DIR}/include/CommObserver.h
    ${COMM_DIR}/include/CommonIncludes.h
    ${COMM_DIR}/include/CommServer.h
    ${COMM_DIR}/include/CommSession.h
    ${COMM_DIR}/include/LoginMessage.h
    ${COMM_DIR}/include/SendQuestionMessage.h
    ${COMM_DIR}/include/StartInitMessage.h

    ${DB_DIR}/DBManagerBase.cpp
    ${DB_DIR}/SQLiteDBManager.cpp
    ${DB_DIR}/include/DBManagerBase.h
    ${DB_DIR}/include/SQLiteDBManager.h

    ${SQLITE_DIR}/source/CppSQLite3.cpp
    ${SQLITE_DIR}/Include/CppSQLite3.h
)

source_group("App" REGULAR_EXPRESSION "^${APP_DIR}/")
source_group("CommLayer" REGULAR_EXPRESSION "^${COMM_DIR}/")
source_group("DatabaseLayer" REGULAR_EXPRESSION "^${DB_DIR}/")
source_group("External" REGULAR_EXPRESSION "^${SQLITE_DIR}/")

quiz_configure_mfc_app(QuizServer)

target_include_directories(QuizServer PRIVATE
    ${APP_DIR}
    ${COMM_DIR}/include
    ${DB_DIR}/include
    ${SQLITE_DIR}/Include
)

target_compile_definitions(QuizServer PRIVATE _SCL_SECURE_NO_WARNINGS)
target_compile_options(QuizServer PRIVATE /wd4005)

target_link_libraries(QuizServer PRIVATE ${SQLITE_DIR}/sqlite3.lib)

# The server needs sqlite3.dll next to it, and opens ..\QuizDB\Quiz.db relative
# to its working directory, so put both where the executable can find them.
add_custom_command(TARGET QuizServer POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SQLITE_DIR}/sqlite3.dll" "$<TARGET_FILE_DIR:QuizServer>"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:QuizServer>/../QuizDB"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_CURRENT_SOURCE_DIR}/QuizDB/Quiz.db"
        "${CMAKE_CURRENT_SOURCE_DIR}/QuizDB/Questions.txt"
        "$<TARGET_FILE_DIR:QuizServer>/../QuizDB"
    COMMENT "Copying sqlite3.dll and the quiz database next to QuizServer"
    VERBATIM
)
