# Builds for the browser. Used by the web preset, before anything else, so it
# also downloads the compiler and Qt.

include("${CMAKE_CURRENT_LIST_DIR}/QuizDownloads.cmake")
quiz_fetch_emscripten()
quiz_fetch_qt()
quiz_fetch_qt_web()

set(QT_HOST_PATH "${QUIZ_QT_DIR}" CACHE PATH "Qt for this computer, with the tools for the build" FORCE)
set(ENV{EMSDK} "${QUIZ_EMSCRIPTEN_DIR}")
# Runs the tests. Otherwise Emscripten takes any Node.js that it finds.
quiz_node_program(CMAKE_CROSSCOMPILING_EMULATOR)
include("${QUIZ_QT_WEB_DIR}/lib/cmake/Qt6/qt.toolchain.cmake")
