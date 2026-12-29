include("${QUIZ_CATCH2_DIR}/extras/Catch.cmake")

function(quiz_add_test name)
    add_executable(${name} ${ARGN})
    target_link_libraries(${name} PRIVATE Catch2::Catch2WithMain)
    catch_discover_tests(${name} PROPERTIES TIMEOUT 120)
endfunction()

# Adds the tests that match this Catch2 filter once more, for these clients:
# "web", or "desktop-web" for the first and the second player. Their names start
# with the prefix, and their label is "end-to-end-web" or "end-to-end-desktop",
# so that ctest can run only those with a web client.
function(quiz_discover_tests_with_clients name filter clients prefix)
    set(label end-to-end-desktop)
    if(clients MATCHES "web")
        set(label end-to-end-web)
    endif()
    # Windows finds Qt's DLLs only through the PATH.
    set(dll_folders)
    if(WIN32)
        set(dll_folders DL_PATHS "${QUIZ_QT_DIR}/bin")
    endif()
    catch_discover_tests(${name}
        TEST_SPEC "${filter}"
        TEST_PREFIX "${prefix}: "
        # Shown in reports. Also keeps these apart from the same tests with
        # other clients, which Catch2 would write to the same file.
        EXTRA_ARGS "--name=${clients}"
        # Listed when the tests run, not when they are built.
        DISCOVERY_MODE PRE_TEST
        ${dll_folders}
        PROPERTIES TIMEOUT 120 ENVIRONMENT "QUIZ_CLIENTS=${clients}" LABELS ${label}
    )
endfunction()
