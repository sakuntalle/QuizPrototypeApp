# Downloads the SQLite 3.13.0 amalgamation (sqlite3.c and sqlite3.h) into the
# build tree. The server compiles it into a static library.
#
# Runs at configure time and is skipped when the files are already there, so
# only the first configure of a build tree downloads anything.
#
# Sets QUIZ_SQLITE_DIR in the caller's scope.

set(QUIZ_SQLITE_URL
    "https://www.sqlite.org/2016/sqlite-amalgamation-3130000.zip")
set(QUIZ_SQLITE_SHA256
    "f9ef8811f5f221d81a3ba811a8dfdcc54b19acc6d8032c74719ff95ed0026611")

function(quiz_fetch_sqlite)
    set(base "${CMAKE_BINARY_DIR}/_deps/sqlite")
    set(dir "${base}/sqlite-amalgamation-3130000")
    set(archive "${base}/sqlite-amalgamation-3130000.zip")

    if(NOT EXISTS "${dir}/sqlite3.c")
        message(STATUS "Downloading SQLite 3.13.0 (2 MB)")
        file(DOWNLOAD "${QUIZ_SQLITE_URL}" "${archive}"
            EXPECTED_HASH SHA256=${QUIZ_SQLITE_SHA256}
            STATUS download_status)
        list(GET download_status 0 download_code)
        if(NOT download_code EQUAL 0)
            list(GET download_status 1 download_error)
            file(REMOVE "${archive}")
            message(FATAL_ERROR
                "Downloading SQLite from ${QUIZ_SQLITE_URL} failed: "
                "${download_error}")
        endif()

        # Unpack into a scratch folder first, so an interrupted unpack is
        # never mistaken for a complete one.
        file(REMOVE_RECURSE "${base}/unpack" "${dir}")
        file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${base}/unpack")
        file(RENAME "${base}/unpack/sqlite-amalgamation-3130000" "${dir}")
        file(REMOVE_RECURSE "${base}/unpack")
        file(REMOVE "${archive}")
    endif()

    set(QUIZ_SQLITE_DIR "${dir}" PARENT_SCOPE)
endfunction()
