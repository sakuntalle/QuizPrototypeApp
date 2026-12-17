set(APP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/QuizClient")
set(COMM_DIR "${PROJECT_SOURCE_DIR}/CommLayer")

# The CommLayer sources include this app's stdafx.h (MFC), so they are
# compiled into the app, not into a library.
add_executable(QuizClient WIN32
    ${APP_DIR}/QuizClient.cpp
    ${APP_DIR}/QuizClient.h
    ${APP_DIR}/QuizClientDlg.cpp
    ${APP_DIR}/QuizClientDlg.h
    ${APP_DIR}/Resource.h
    ${APP_DIR}/stdafx.h
    ${APP_DIR}/targetver.h
    ${APP_DIR}/QuizClient.rc
    ${APP_DIR}/res/QuizClient.manifest

    ${COMM_DIR}/source/CommBase.cpp
    ${COMM_DIR}/source/CommClient.cpp
    ${COMM_DIR}/source/CommHandler.cpp
    ${COMM_DIR}/source/CommMessageBase.cpp
    ${COMM_DIR}/source/CommMessageFactory.cpp
    ${COMM_DIR}/source/CommObserver.cpp
    ${COMM_DIR}/source/LoginMessage.cpp
    ${COMM_DIR}/source/SendQuestionMessage.cpp
    ${COMM_DIR}/source/StartInitMessage.cpp
    ${COMM_DIR}/include/CommBase.h
    ${COMM_DIR}/include/CommClient.h
    ${COMM_DIR}/include/CommHandler.h
    ${COMM_DIR}/include/CommHandlerHelpers.h
    ${COMM_DIR}/include/CommMessageBase.h
    ${COMM_DIR}/include/CommMessageFactory.h
    ${COMM_DIR}/include/CommObserver.h
    ${COMM_DIR}/include/CommonIncludes.h
    ${COMM_DIR}/include/LoginMessage.h
    ${COMM_DIR}/include/SendQuestionMessage.h
    ${COMM_DIR}/include/StartInitMessage.h
)

source_group("App" REGULAR_EXPRESSION "^${APP_DIR}/")
source_group("CommLayer" REGULAR_EXPRESSION "^${COMM_DIR}/")

quiz_configure_mfc_app(QuizClient)

target_include_directories(QuizClient PRIVATE
    ${APP_DIR}
    ${COMM_DIR}/include
)
