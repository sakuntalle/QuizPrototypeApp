# The original MFC quiz server and client, included when QUIZ_BUILD_MFC is on.
# They stay until the cross-platform apps replace them.
#
# Windows only for now: both apps use MFC. The code was written for Visual
# Studio 2013 (toolset v120) as a 32-bit build.
#
# Build from a Developer Command Prompt, out of the source tree:
#
#   cmake -S . -B build-mfc -A Win32 -T v120 -DQUIZ_BUILD_MFC=ON
#   cmake --build build-mfc --config Debug
#
# The executables end up in build-mfc/bin/<Config>/.
#
# SQLite 3.13.0 is not kept in this repository either: the first configure
# downloads it into the build tree (see cmake/QuizFetchSqlite.cmake), unless
# QUIZ_SQLITE_DIR points at a folder with sqlite3.c and sqlite3.h.
#
# Boost 1.60.0 is not kept in this repository. If it is not in
# External/boost_1_60_0 (ignored by git) or wherever QUIZ_BOOST_ROOT points,
# the first configure downloads it into the build tree and builds the
# libraries the apps need (see cmake/QuizFetchBoost.cmake). That takes a few
# minutes; later configures reuse it. Turn QUIZ_FETCH_BOOST off to stop the
# download and use only a Boost you provide.

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR
        "QuizApp only builds on Windows with MSVC for now (it uses MFC).")
endif()

enable_language(C RC)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "QuizApp must be built as 32-bit, the only configuration it was "
        "written and tested for. With a Visual Studio generator, pass "
        "-A Win32.")
endif()

set(QUIZ_EXTERNAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External")

set(QUIZ_BOOST_ROOT "${QUIZ_EXTERNAL_DIR}/boost_1_60_0"
    CACHE PATH "Boost root directory (contains the boost/ headers folder)")
option(QUIZ_FETCH_BOOST
    "Download and build Boost 1.60.0 if QUIZ_BOOST_ROOT has no Boost" ON)

if(EXISTS "${QUIZ_BOOST_ROOT}/boost/version.hpp")
    set(QUIZ_BOOST_LIBRARYDIR "${QUIZ_BOOST_ROOT}/stage/lib"
        CACHE PATH "Directory containing the compiled Boost libraries")
elseif(QUIZ_FETCH_BOOST)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuizFetchBoost.cmake")
    quiz_fetch_boost()
else()
    message(FATAL_ERROR
        "Boost headers not found in ${QUIZ_BOOST_ROOT}. Set QUIZ_BOOST_ROOT "
        "to a Boost 1.60.0 folder, or turn QUIZ_FETCH_BOOST on to download "
        "and build it automatically.")
endif()

file(GLOB QUIZ_BOOST_SYSTEM_LIBS "${QUIZ_BOOST_LIBRARYDIR}/libboost_system-*.lib")
if(NOT QUIZ_BOOST_SYSTEM_LIBS)
    message(FATAL_ERROR
        "No compiled Boost libraries found in ${QUIZ_BOOST_LIBRARYDIR}. "
        "Build them with b2 (see cmake/QuizFetchBoost.cmake for the "
        "command), or set QUIZ_BOOST_LIBRARYDIR to where they are.")
endif()

# Boost 1.60 predates Visual Studio 2017 and names its libraries after the
# compiler version (vc120 for VS 2013), so newer compilers may not link.
if(NOT MSVC_VERSION EQUAL 1800)
    message(WARNING
        "This compiler is MSVC_VERSION ${MSVC_VERSION}, but the project and "
        "Boost 1.60 target Visual Studio 2013 (1800). If Boost fails to "
        "build or link, configure with -T v120 or use a newer Boost.")
endif()

# SQLite 3.13.0, compiled from its amalgamation into a static library. It is
# downloaded into the build tree unless QUIZ_SQLITE_DIR points at a folder
# that already has sqlite3.c and sqlite3.h.
set(QUIZ_SQLITE_DIR ""
    CACHE PATH "Folder with the SQLite amalgamation; empty to download it")
if(NOT QUIZ_SQLITE_DIR)
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuizFetchSqlite.cmake")
    quiz_fetch_sqlite()
endif()
if(NOT EXISTS "${QUIZ_SQLITE_DIR}/sqlite3.c")
    message(FATAL_ERROR "sqlite3.c not found in ${QUIZ_SQLITE_DIR}.")
endif()

add_library(quiz_sqlite3 STATIC "${QUIZ_SQLITE_DIR}/sqlite3.c")
target_include_directories(quiz_sqlite3 PUBLIC "${QUIZ_SQLITE_DIR}")

# Use MFC as a shared DLL, as the original Visual Studio projects did.
set(CMAKE_MFC_FLAG 2)

# Both executables go to bin/<Config>/, next to each other, for every generator.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/$<CONFIG>")

# Settings shared by both MFC applications.
function(quiz_configure_mfc_app target)
    # Shared MFC DLL, Unicode build. _AFXDLL is also what makes non-Visual
    # Studio generators (Ninja, NMake) link the MFC DLL.
    set_target_properties(${target} PROPERTIES
        VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:${target}>")
    target_compile_definitions(${target} PRIVATE _AFXDLL UNICODE _UNICODE)
    target_compile_options(${target} PRIVATE /W3 /sdl)
    # The Unicode MFC entry point lives in the MFC library, so name it.
    target_link_options(${target} PRIVATE /ENTRY:wWinMainCRTStartup)

    # Boost libraries (system, serialization, date_time, regex) are linked by
    # Boost's auto-linking pragmas, so only the search path is needed here.
    target_include_directories(${target} SYSTEM PRIVATE "${QUIZ_BOOST_ROOT}")
    target_link_directories(${target} PRIVATE "${QUIZ_BOOST_LIBRARYDIR}")
endfunction()

add_subdirectory(QuizServer)
add_subdirectory(QuizClient)
