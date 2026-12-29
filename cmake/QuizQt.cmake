# Finds Qt, for the client and its tests. It is always the one that the project
# downloads, never another one on this computer.

include(cmake/QuizDownloads.cmake)
if(NOT EMSCRIPTEN) # the web toolchain already has it
    quiz_fetch_qt()
    list(PREPEND CMAKE_PREFIX_PATH "${QUIZ_QT_DIR}")
    set(Qt6_DIR "${QUIZ_QT_DIR}/lib/cmake/Qt6" CACHE PATH "Qt's CMake files" FORCE)
endif()
find_package(Qt6 ${QUIZ_QT_VERSION} EXACT REQUIRED COMPONENTS Core Gui Quick QuickTest Test WebSockets)
qt_standard_project_setup(REQUIRES 6.8)
# On Windows, Qt has just set one folder for all programs. Use the same folders as
# on the other systems instead, so that only the client is next to its copy of Qt.
unset(CMAKE_RUNTIME_OUTPUT_DIRECTORY)
