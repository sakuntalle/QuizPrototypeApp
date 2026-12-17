# QuizApp: an MFC quiz server and client.
#
# Windows only for now: both apps use MFC, and the bundled SQLite binaries are
# 32-bit. The code was written for Visual Studio 2013 (toolset v120).
#
# The Boost 1.60 headers are bundled, but its compiled libraries are not kept
# in git, and neither are Boost's build tools. Build the libraries the apps
# link against once, from the Boost 1.60.0 source release (boost.org release
# archive), in a Developer Command Prompt for VS 2013:
#
#   cd <boost_1_60_0 source folder>
#   bootstrap.bat
#   b2 toolset=msvc-12.0 address-model=32 link=static runtime-link=shared
#      threading=multi variant=debug,release --with-system
#      --with-serialization --with-date_time --with-regex stage
#
# and copy its stage\lib folder to External\boost_1_60_0\stage\lib (or pass
# -DQUIZ_BOOST_LIBRARYDIR=<boost_1_60_0 source folder>\stage\lib below).
#
# Then build the apps, out of the source tree:
#
#   cmake -S . -B build -A Win32 -T v120
#   cmake --build build --config Debug
#
# The executables end up in build/bin/<Config>/.
#
# To use another Boost, point QUIZ_BOOST_ROOT at it (headers in
# QUIZ_BOOST_ROOT, compiled libraries in QUIZ_BOOST_LIBRARYDIR).

cmake_minimum_required(VERSION 3.16)

project(QuizApp LANGUAGES CXX)

if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR
        "QuizApp only builds on Windows with MSVC for now (it uses MFC).")
endif()

enable_language(RC)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "QuizApp must be built as 32-bit: the bundled SQLite binaries "
        "are x86. With a Visual Studio generator, pass -A Win32.")
endif()

set(QUIZ_EXTERNAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External")

set(QUIZ_BOOST_ROOT "${QUIZ_EXTERNAL_DIR}/boost_1_60_0"
    CACHE PATH "Boost root directory (contains the boost/ headers folder)")
set(QUIZ_BOOST_LIBRARYDIR "${QUIZ_BOOST_ROOT}/stage/lib"
    CACHE PATH "Directory containing the compiled Boost libraries")

file(GLOB QUIZ_BOOST_SYSTEM_LIBS "${QUIZ_BOOST_LIBRARYDIR}/libboost_system-*.lib")
if(NOT QUIZ_BOOST_SYSTEM_LIBS)
    message(FATAL_ERROR
        "No compiled Boost libraries found in ${QUIZ_BOOST_LIBRARYDIR}. "
        "Build them with b2 as described at the top of CMakeLists.txt, or set "
        "QUIZ_BOOST_LIBRARYDIR to where they are.")
endif()

# Boost 1.60 predates Visual Studio 2017 and names its libraries after the
# compiler version (vc120 for VS 2013), so newer compilers may not link.
if(QUIZ_BOOST_ROOT STREQUAL "${QUIZ_EXTERNAL_DIR}/boost_1_60_0"
        AND NOT MSVC_VERSION EQUAL 1800)
    message(WARNING
        "This compiler is MSVC_VERSION ${MSVC_VERSION}, but the bundled "
        "Boost 1.60 targets Visual Studio 2013 (1800). If Boost fails to "
        "build or link, configure with -T v120 or set QUIZ_BOOST_ROOT to a "
        "newer Boost.")
endif()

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
