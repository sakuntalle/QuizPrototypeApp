# Downloads the Boost 1.60.0 source release into the build tree and builds the
# libraries QuizApp links against (system, serialization, date_time, regex).
#
# Runs at configure time, so the headers and libraries exist before the targets
# are set up. Each step is skipped when its result is already there, so only
# the first configure of a build tree downloads and builds anything.
#
# Sets QUIZ_BOOST_ROOT and QUIZ_BOOST_LIBRARYDIR in the caller's scope.

set(QUIZ_BOOST_URL
    "https://archives.boost.io/release/1.60.0/source/boost_1_60_0.7z")
# Official checksum, from https://www.boost.org/users/history/version_1_60_0.html
set(QUIZ_BOOST_SHA256
    "a2488c452694e6d5c6496dc22a1eb7dd02e4dcfbac4003eea7b754b2590b2aa2")

function(quiz_fetch_boost)
    set(base "${CMAKE_BINARY_DIR}/_deps/boost")
    set(root "${base}/boost_1_60_0")
    set(stage "${base}/stage")
    set(archive "${base}/boost_1_60_0.7z")

    # Boost 1.60's build tools know Visual Studio 2013 and 2015, not later ones.
    if(MSVC_VERSION EQUAL 1800)
        set(bootstrap_toolset vc12)
        set(msvc_version 12.0)
    elseif(MSVC_VERSION EQUAL 1900)
        set(bootstrap_toolset vc14)
        set(msvc_version 14.0)
    else()
        message(FATAL_ERROR
            "Boost 1.60 can only be built automatically with the Visual Studio "
            "2013 or 2015 toolset (configure with -T v120), but this compiler "
            "is MSVC_VERSION ${MSVC_VERSION}. Alternatively, build Boost "
            "yourself and set QUIZ_BOOST_ROOT to it.")
    endif()

    # 1. Download and unpack the source release.
    if(NOT EXISTS "${root}/boost/version.hpp")
        if(NOT EXISTS "${archive}")
            message(STATUS "Downloading Boost 1.60.0 (71 MB)")
            file(DOWNLOAD "${QUIZ_BOOST_URL}" "${archive}.part"
                EXPECTED_HASH SHA256=${QUIZ_BOOST_SHA256}
                SHOW_PROGRESS
                STATUS download_status)
            list(GET download_status 0 download_code)
            if(NOT download_code EQUAL 0)
                list(GET download_status 1 download_error)
                file(REMOVE "${archive}.part")
                message(FATAL_ERROR
                    "Downloading Boost from ${QUIZ_BOOST_URL} failed: "
                    "${download_error}")
            endif()
            file(RENAME "${archive}.part" "${archive}")
        endif()

        message(STATUS "Unpacking Boost 1.60.0")
        # Unpack into a scratch folder first, so an interrupted unpack is
        # never mistaken for a complete one.
        file(REMOVE_RECURSE "${base}/unpack" "${root}")
        file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${base}/unpack")
        file(RENAME "${base}/unpack/boost_1_60_0" "${root}")
        file(REMOVE_RECURSE "${base}/unpack")
        file(REMOVE "${archive}")
    endif()

    # 2. Build the libraries the apps link against.
    file(GLOB built_libs "${stage}/lib/libboost_system-*.lib")
    if(NOT built_libs)
        set(log "${base}/build.log")
        message(STATUS "Building the Boost libraries (takes a few minutes, "
                       "log in ${log})")

        if(NOT EXISTS "${root}/b2.exe")
            execute_process(
                COMMAND cmd /c bootstrap.bat ${bootstrap_toolset}
                WORKING_DIRECTORY "${root}"
                OUTPUT_FILE "${log}" ERROR_FILE "${log}"
                RESULT_VARIABLE bootstrap_result)
            if(NOT bootstrap_result EQUAL 0 OR NOT EXISTS "${root}/b2.exe")
                message(FATAL_ERROR
                    "Building Boost's build tool failed; see ${log} and "
                    "${root}/bootstrap.log.")
            endif()
        endif()

        # Configure b2 for exactly this Visual Studio version, rather than
        # whichever one bootstrap.bat found, in case several are installed.
        file(WRITE "${root}/project-config.jam" "using msvc : ${msvc_version} ;\n")

        cmake_host_system_information(RESULT jobs QUERY NUMBER_OF_LOGICAL_CORES)
        execute_process(
            COMMAND "${root}/b2.exe"
                toolset=msvc-${msvc_version} address-model=32
                link=static runtime-link=shared threading=multi
                variant=debug,release
                --with-system --with-serialization
                --with-date_time --with-regex
                "--build-dir=${base}/build" "--stagedir=${stage}"
                -j${jobs} stage
            WORKING_DIRECTORY "${root}"
            OUTPUT_FILE "${log}" ERROR_FILE "${log}"
            RESULT_VARIABLE b2_result)
        file(GLOB built_libs "${stage}/lib/libboost_system-*.lib")
        if(NOT b2_result EQUAL 0 OR NOT built_libs)
            message(FATAL_ERROR "Building the Boost libraries failed; see ${log}.")
        endif()
        # The intermediate object files are no longer needed.
        file(REMOVE_RECURSE "${base}/build")
    endif()

    set(QUIZ_BOOST_ROOT "${root}" PARENT_SCOPE)
    set(QUIZ_BOOST_LIBRARYDIR "${stage}/lib" PARENT_SCOPE)
endfunction()
