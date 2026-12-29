# Downloads Playwright and the browsers that the tests of the web client use.
# Runs as a part of the build of those tests, with CMake's -P option.
#
# Each version of Playwright works with one version of each browser. To change
# it, change the version and its hash here, and then the browsers: this prints
# their addresses for this computer, and for any other one if
# PLAYWRIGHT_HOST_PLATFORM_OVERRIDE names it, such as ubuntu26.04-arm64:
#
#   node build/deps/playwright/package/cli.js install --dry-run --only-shell chromium webkit

include("${CMAKE_CURRENT_LIST_DIR}/QuizDownloads.cmake")

function(quiz_fetch_playwright)
    set(version 1.66.1)
    quiz_add_archive("${QUIZ_PLAYWRIGHT_DIR}" 278b23535e0c0047aba3e773dc6733320afcc029d045664ee56b6e0d272ec743
        "https://registry.npmjs.org/playwright-core/-/playwright-core-${version}.tgz")
    quiz_fetch("Playwright ${version}" "${QUIZ_PLAYWRIGHT_DIR}")
endfunction()

set(browser_site "https://cdn.playwright.dev")
set(browser_hashes
    builds/cft/161.0.8219.4/linux-arm64/chrome-headless-shell-linux-arm64.zip
        92677b97e77ff53aea4b4711b03521179adb880d199b90ba0b838e17273ec5e9
    builds/cft/161.0.8219.4/linux64/chrome-headless-shell-linux64.zip
        5a72bbd73f9031eaca95a604d8e0c2a88286bf35109f2036928ca28c0152a430
    builds/cft/161.0.8219.4/mac-arm64/chrome-headless-shell-mac-arm64.zip
        e83e1a940a6cda44cdc72a07c85da0452997723018761cf560de28cb7d3535c7
    builds/cft/161.0.8219.4/mac-x64/chrome-headless-shell-mac-x64.zip
        92462e2436870bcefffb92ddcfc02d3f6132cd121761d48aa97819ba984b321a
    dbazure/download/playwright/builds/webkit/2251/webkit-mac-14-arm64.zip
        2754eca5bab8773a6b1315528e7d8f342977ace799b3a91314e1be0cb324ee49
    dbazure/download/playwright/builds/webkit/2251/webkit-mac-14.zip
        50ce5d7004274b01b106dda5ceee6703013b7bd0d0384457cd93a524ced34202
    dbazure/download/playwright/builds/webkit/2413/webkit-debian-12-arm64.zip
        272b73c2cb03717355afd0ae78f4c85b3c3fbbde06fbca03600fc28260a06916
    dbazure/download/playwright/builds/webkit/2413/webkit-debian-12.zip
        e0a35320d1aa151322f0dae2d8b950e0da40d3a73438bd58e5eda299fe677ebd
    dbazure/download/playwright/builds/webkit/2413/webkit-debian-13-arm64.zip
        8eb4783a3d6d01c990806ea34e649df6db29de58b9bc785ea6acc77ab16127db
    dbazure/download/playwright/builds/webkit/2413/webkit-debian-13.zip
        1a6392f1b0f3196f029d1bdb2459dedfc0604d632e33e014fd5d16676eb27346
    dbazure/download/playwright/builds/webkit/2413/webkit-mac-15-arm64.zip
        2f8f07eee3a47d32d04631d8c1ee6eb45897634541bb374aedc33aff67bd770b
    dbazure/download/playwright/builds/webkit/2413/webkit-mac-15.zip
        2fc8ce6c7db5b61c428028486ff1976c68174913d6ab1df33e59fc7a995148b7
    dbazure/download/playwright/builds/webkit/2413/webkit-mac-26-arm64.zip
        33342756fbc4a5252ba0d0ca3a8d98fd6ede82f4abad7bdef6b3196b3832cecf
    dbazure/download/playwright/builds/webkit/2413/webkit-mac-26.zip
        ab42a5d279a4c283edee710c8d0211b6315ed24739e98ce62d14fc4387fc50b5
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-22.04-arm64.zip
        7ecb09b2452a1d20dbb2c092d2f7158d6ca556a099062a63144ac0c5c93ca07d
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-22.04.zip
        8f61cceba0569eae6ccf7f9df6de219c250fbbd736e458ccbc1613804d7153f1
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-24.04-arm64.zip
        006ca853dc029070ed610c2fb866f7fb765162b1ab4ca039a6dd90c89ae2c2a5
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-24.04.zip
        16c5b6a01d0208bb79e554f0d18d43099c98530ad0598f3b594e71e759c801ea
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-26.04-arm64.zip
        88a199d4d020b105b2fea3304d438970bbd15de3109a225cd31be856dcf2dc0d
    dbazure/download/playwright/builds/webkit/2413/webkit-ubuntu-26.04.zip
        bc42f3981a751908be69651e9e650471298db79e4c739222f591ed04fc3fcd08)

function(quiz_fetch_browsers)
    # Playwright knows which files are for this computer, and where it expects
    # them. It would also download them, but without checking what it gets.
    quiz_node_program(node)
    set(ENV{PLAYWRIGHT_BROWSERS_PATH} "${QUIZ_BROWSERS_DIR}")
    execute_process(
        COMMAND "${node}" "${QUIZ_PLAYWRIGHT_DIR}/package/cli.js" install --dry-run --only-shell chromium webkit
        OUTPUT_VARIABLE plan COMMAND_ERROR_IS_FATAL ANY)
    string(REGEX MATCHALL "Install location:[^\n]*\n *Download url:[^\n]*" downloads "${plan}")
    foreach(download IN LISTS downloads)
        string(REGEX MATCH "Install location: *([^\n]*)\n *Download url: *([^\n]*)" ignored "${download}")
        set(browser_folder "${CMAKE_MATCH_1}")
        set(url "${CMAKE_MATCH_2}")
        if(url MATCHES "/ffmpeg/") # only for recording videos
            continue()
        endif()
        string(REPLACE "${browser_site}/" "" file "${url}")
        list(FIND browser_hashes "${file}" index)
        if(index EQUAL -1)
            message(FATAL_ERROR "The tests have no browser for this computer: ${url} isn't in ${CMAKE_CURRENT_FUNCTION_LIST_FILE}.")
        endif()
        math(EXPR index "${index} + 1")
        list(GET browser_hashes ${index} hash)
        quiz_add_archive("${browser_folder}" ${hash} "${url}")
    endforeach()
    quiz_fetch("the browsers for the tests" "${QUIZ_BROWSERS_DIR}")
endfunction()

quiz_fetch_node()
quiz_fetch_playwright()
quiz_fetch_browsers()
file(TOUCH "${QUIZ_STAMP}")
