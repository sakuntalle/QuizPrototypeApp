# Installs Playwright and the browsers that the tests of the web client use.
# Runs as a part of the build of those tests, with CMake's -P option. The
# versions are locked by tests/e2e/web/package-lock.json, as each version of
# Playwright comes with one version of each browser.

include("${CMAKE_CURRENT_LIST_DIR}/QuizDownloads.cmake")
quiz_fetch_node()
quiz_node_program(node)
get_filename_component(node_folder "${node}" DIRECTORY)
find_file(npm npm-cli.js REQUIRED NO_CACHE NO_DEFAULT_PATH PATHS
    "${node_folder}/../lib/node_modules/npm/bin"
    "${node_folder}/node_modules/npm/bin") # on Windows

set(ENV{PLAYWRIGHT_BROWSERS_PATH} "${QUIZ_BROWSERS_DIR}")
set(tests_dir "${CMAKE_CURRENT_LIST_DIR}/../tests/e2e/web")
file(LOCK "${QUIZ_DEPS_DIR}/browsers.lock")
execute_process(COMMAND "${node}" "${npm}" ci --no-audit --no-fund
    WORKING_DIRECTORY "${tests_dir}" COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${node}" node_modules/playwright/cli.js install chromium webkit
    WORKING_DIRECTORY "${tests_dir}" COMMAND_ERROR_IS_FATAL ANY)
file(TOUCH "${QUIZ_STAMP}")
