# Downloads Qt, Emscripten and Node.js into build/deps, which all builds share.
#
# These are the only versions that the project is built with. Each download is
# checked against its hash. To change a version, change the addresses and the
# hashes together: Qt publishes them next to each file, as <file>.sha256, and
# every version of Qt needs one particular version of Emscripten.

include_guard()

set(QUIZ_QT_VERSION 6.12.1)
set(QUIZ_EMSCRIPTEN_VERSION 5.0.5)

get_filename_component(QUIZ_DEPS_DIR "${CMAKE_CURRENT_LIST_DIR}/../build/deps" ABSOLUTE)
set(QUIZ_QT_DIR "${QUIZ_DEPS_DIR}/qt")
set(QUIZ_QT_WEB_DIR "${QUIZ_DEPS_DIR}/qt-web")
set(QUIZ_EMSCRIPTEN_DIR "${QUIZ_DEPS_DIR}/emscripten")
set(QUIZ_NODE_DIR "${QUIZ_DEPS_DIR}/node")
set(QUIZ_BROWSERS_DIR "${QUIZ_DEPS_DIR}/browsers")

# Adds an archive to the ones that quiz_fetch will unpack.
macro(quiz_add_archive folder hash url)
    list(APPEND archive_folders "${folder}")
    list(APPEND archive_hashes ${hash})
    list(APPEND archive_urls "${url}")
endmacro()

# Unpacks the added archives into the folder, unless it already has exactly
# these. A folder with other versions is replaced.
function(quiz_fetch name folder)
    set(contents_file "${folder}/quiz-contents.txt")
    file(MAKE_DIRECTORY "${QUIZ_DEPS_DIR}")
    # Another build may be downloading the same files.
    file(LOCK "${QUIZ_DEPS_DIR}/lock" GUARD FUNCTION)
    if(EXISTS "${contents_file}")
        file(READ "${contents_file}" contents)
        if(contents STREQUAL "${archive_hashes}")
            return()
        endif()
    endif()

    message(STATUS "Downloading ${name}. This happens only once.")
    file(REMOVE_RECURSE "${folder}")
    foreach(archive_folder hash url IN ZIP_LISTS archive_folders archive_hashes archive_urls)
        get_filename_component(file_name "${url}" NAME)
        set(archive "${QUIZ_DEPS_DIR}/${hash}")
        message(STATUS "  ${file_name}")
        foreach(attempt RANGE 1 3)
            file(DOWNLOAD "${url}" "${archive}" STATUS status SHOW_PROGRESS INACTIVITY_TIMEOUT 60 TLS_VERIFY ON)
            list(GET status 0 error)
            if(error EQUAL 0)
                break()
            endif()
        endforeach()
        if(NOT error EQUAL 0)
            file(REMOVE "${archive}")
            message(FATAL_ERROR "Can't download ${url}: ${status}")
        endif()
        file(SHA256 "${archive}" actual_hash)
        if(NOT actual_hash STREQUAL hash)
            file(REMOVE "${archive}")
            message(FATAL_ERROR "${url} isn't the file that this project expects. Its hash is ${actual_hash}, not ${hash}.")
        endif()
        file(ARCHIVE_EXTRACT INPUT "${archive}" DESTINATION "${archive_folder}")
        file(REMOVE "${archive}")
    endforeach()
    file(WRITE "${contents_file}" "${archive_hashes}")
endfunction()

set(qt_site "https://download.qt.io/online/qtsdkrepository")

# Qt for this computer, for the desktop client and for the tools that the web
# client is built with.
function(quiz_fetch_qt)
    set(folder "${QUIZ_QT_DIR}")
    set(computer "${CMAKE_HOST_SYSTEM_NAME} ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    if(computer MATCHES "^Darwin")
        set(from "${qt_site}/mac_x64/desktop/qt6_6121/qt6_6121/qt.qt6.6121")
        set(build 6.12.1-0-202611180803)
        quiz_add_archive("${folder}" e62976c77ce878b1aa04eac204a5e77eafe08cba7aae7fbf545f00b7df12978c
            "${from}.clang_64/${build}qtbase-MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z")
        quiz_add_archive("${folder}" 08f53c1a370e2f86f9bc5f7c6b4987b385069f1573fc20555208b54040415106
            "${from}.clang_64/${build}qtdeclarative-MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z")
        quiz_add_archive("${folder}" ea786535052c13deea2a54124572df363a5c29d4de0908995f13ce2130df3860
            "${from}.clang_64/${build}qtsvg-MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z")
        quiz_add_archive("${folder}" bd2257a389e3e1030b14d9f46d8a4c721cce3a9b81e902700fc55c50c6c819af
            "${from}.addons.qtwebsockets.clang_64/${build}qtwebsockets-MacOS-MacOS_26-Clang-MacOS-MacOS_26-X86_64-ARM64.7z")
    elseif(computer MATCHES "^Linux (x86_64|AMD64)$")
        set(from "${qt_site}/linux_x64/desktop/qt6_6121/qt6_6121/qt.qt6.6121")
        set(build 6.12.1-0-202611180427)
        quiz_add_archive("${folder}" 4d788ab11c38af56f0d6fead23cf6e133e5fb9c8c31ffe41bfc1df2a21c1dc39
            "${from}.linux_gcc_64/${build}qtbase-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64.7z")
        quiz_add_archive("${folder}" f1099a9debf5c610ea4d59504dda85b62536febc62e68f47e47cb65c870f08d5
            "${from}.linux_gcc_64/${build}qtdeclarative-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64.7z")
        quiz_add_archive("${folder}" 7f1be015cf4adb403e671410931605da3ec4d446cd18407fdac16199dab2e75e
            "${from}.linux_gcc_64/${build}qtsvg-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64.7z")
        quiz_add_archive("${folder}" 9952c01342416ceec7ac7167c80a454e95c7a837fa255ccc96190a90ff5fbf97
            "${from}.addons.qtwebsockets.linux_gcc_64/${build}qtwebsockets-Linux-RHEL_9_6-GCC-Linux-RHEL_9_6-X86_64.7z")
        quiz_add_archive("${folder}/lib" 5e2f2e0016e4c3264a2eb38073e65f4a39b7aea8d48424e205551b3ac44c5937
            "${from}.linux_gcc_64/${build}icu-linux-Rhel8.6-x86_64.7z")
    elseif(computer MATCHES "^Linux (aarch64|arm64)$")
        set(from "${qt_site}/linux_arm64/desktop/qt6_6121/qt6_6121/qt.qt6.6121")
        set(build 6.12.1-0-202611180427)
        quiz_add_archive("${folder}" 3d8b0545a35d1fc7f247efabbdc596163b8b78c2414a618eba00e3d92d49434b
            "${from}.linux_gcc_arm64/${build}qtbase-Linux-Ubuntu_24_04-GCC-Linux-Ubuntu_24_04-AARCH64.7z")
        quiz_add_archive("${folder}" fd9f4351c6d8968ec1d9e6a9502f3b381f4f59170c8875660a22456f1bb0326d
            "${from}.linux_gcc_arm64/${build}qtdeclarative-Linux-Ubuntu_24_04-GCC-Linux-Ubuntu_24_04-AARCH64.7z")
        quiz_add_archive("${folder}" 1f833f8f27dcea5257fb172839c78890bdb34c84d1a002bb26c738bddab27a39
            "${from}.linux_gcc_arm64/${build}qtsvg-Linux-Ubuntu_24_04-GCC-Linux-Ubuntu_24_04-AARCH64.7z")
        quiz_add_archive("${folder}" 42b0c0c2e1cb87a2bab74b3264585822df5e38f76f7dc5552fa57f1a3223707b
            "${from}.addons.qtwebsockets.linux_gcc_arm64/${build}qtwebsockets-Linux-Ubuntu_24_04-GCC-Linux-Ubuntu_24_04-AARCH64.7z")
        quiz_add_archive("${folder}/lib" 8a40af7bcdb6965c1de0a37b3d5ed6dad95760307ace80b192edb996e46d8799
            "${from}.linux_gcc_arm64/${build}icu-linux-Debian11.6-arm64.7z")
    elseif(computer MATCHES "^Windows (x86_64|AMD64)$")
        set(from "${qt_site}/windows_x86/desktop/qt6_6121/qt6_6121_msvc2022_64/qt.qt6.6121")
        set(build 6.12.1-0-202611180427)
        quiz_add_archive("${folder}" 7e96dac9569f350c4e328be9f4a53ed18175ebfeec3e997cdd16832582ceb71e
            "${from}.win64_msvc2022_64/${build}qtbase-Windows-Windows_11_24H2-MSVC2022-Windows-Windows_11_24H2-X86_64.7z")
        quiz_add_archive("${folder}" 00e0c3b59893fdb19379a50d695a795ba0264c5038c99b6f291f5b42752ebbe1
            "${from}.win64_msvc2022_64/${build}qtdeclarative-Windows-Windows_11_24H2-MSVC2022-Windows-Windows_11_24H2-X86_64.7z")
        quiz_add_archive("${folder}" a45551f4e5876ad1b2cd8d969967f78f5040f3c31cf9991892a3da130b8ee739
            "${from}.win64_msvc2022_64/${build}qtsvg-Windows-Windows_11_24H2-MSVC2022-Windows-Windows_11_24H2-X86_64.7z")
        quiz_add_archive("${folder}" aaac3376a4d010325be4ad3a7462cdf462dc9c650ce3ab4e5aa61fe829091fb0
            "${from}.addons.qtwebsockets.win64_msvc2022_64/${build}qtwebsockets-Windows-Windows_11_24H2-MSVC2022-Windows-Windows_11_24H2-X86_64.7z")
        quiz_add_archive("${folder}/bin" 0a3913ba2b7472043a5eb7cbb5d081cf8753ae76fea92856545e9b54c8a8b9ea
            "${from}.win64_msvc2022_64/${build}opengl32sw-64-mesa_11_2_2-signed_sha256.7z")
    else()
        message(FATAL_ERROR "The client can't be built on this kind of computer (${computer}). "
            "To build only the server, use the server-only-debug preset.")
    endif()
    quiz_fetch("Qt ${QUIZ_QT_VERSION}" "${folder}")
endfunction()

# Qt for WebAssembly.
function(quiz_fetch_qt_web)
    set(folder "${QUIZ_QT_WEB_DIR}")
    set(from "${qt_site}/all_os/wasm/qt6_6121/qt6_6121_wasm_singlethread/qt.qt6.6121")
    set(build 6.12.1-0-202611180426)
    quiz_add_archive("${folder}" 9126085b094422fb7d69b7fbc440053b88b0046be9ffa963cad3d7e6cc29ce81
        "${from}.wasm_singlethread/${build}qtbase-Windows-Windows_11_24H2-Clang-Windows-WebAssembly-X86_64.7z")
    quiz_add_archive("${folder}" 4cdd30f2d42efc642d4f3cd5f4db80135e2fc09c9a5269c9d18ec75636663a3d
        "${from}.wasm_singlethread/${build}qtdeclarative-Windows-Windows_11_24H2-Clang-Windows-WebAssembly-X86_64.7z")
    quiz_add_archive("${folder}" a7009bf43cd8c9f3862f46a2903ce6ae435fdbadb0d651cd1851ec34174da984
        "${from}.wasm_singlethread/${build}qtsvg-Windows-Windows_11_24H2-Clang-Windows-WebAssembly-X86_64.7z")
    quiz_add_archive("${folder}" 7aeeda20693e3c918a74963c5014328819fb4e3617f9b5d3d83d9ebf5bb337a1
        "${from}.addons.qtwebsockets.wasm_singlethread/${build}qtwebsockets-Windows-Windows_11_24H2-Clang-Windows-WebAssembly-X86_64.7z")
    quiz_fetch("Qt ${QUIZ_QT_VERSION} for WebAssembly" "${folder}")
endfunction()

# Node.js, which Emscripten and the tests of the web client use.
set(QUIZ_NODE_VERSION 24.19.0)

# Finds the name of the download for this computer, and its type and hash.
macro(quiz_choose_node)
    set(computer "${CMAKE_HOST_SYSTEM_NAME} ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    if(computer STREQUAL "Darwin arm64")
        set(node_name node-v${QUIZ_NODE_VERSION}-darwin-arm64)
        set(node_type tar.gz)
        set(node_hash 8294b7aa9b03997481c06babf1e8b270c859358f27da57a11509afe537ac381d)
    elseif(computer STREQUAL "Darwin x86_64")
        set(node_name node-v${QUIZ_NODE_VERSION}-darwin-x64)
        set(node_type tar.gz)
        set(node_hash d1b5e999db158c62fe8f7267a4476b035d8bd93b1a605bac24a3f0dd166e3316)
    elseif(computer MATCHES "^Linux (x86_64|AMD64)$")
        set(node_name node-v${QUIZ_NODE_VERSION}-linux-x64)
        set(node_type tar.xz)
        set(node_hash 14b342e71204f811bde6153be8e04b62aef63c236fef92b55f9c83154b409647)
    elseif(computer MATCHES "^Linux (aarch64|arm64)$")
        set(node_name node-v${QUIZ_NODE_VERSION}-linux-arm64)
        set(node_type tar.xz)
        set(node_hash 01443c1e1a29e531ccad5a46fefa6df490d2189c49f7955904aecdbb0fe86fdc)
    elseif(computer MATCHES "^Windows (x86_64|AMD64)$")
        set(node_name node-v${QUIZ_NODE_VERSION}-win-x64)
        set(node_type zip)
        set(node_hash 57f71ab3652e797d84acddc79c81cc9ff1c6ddb2a1974cdb83f00fee9bff4c73)
    else()
        message(FATAL_ERROR "There is no Node.js for this kind of computer (${computer}).")
    endif()
endmacro()

# Where the program is, or will be once it is downloaded.
function(quiz_node_program out_var)
    quiz_choose_node()
    if(node_type STREQUAL "zip")
        set(${out_var} "${QUIZ_NODE_DIR}/${node_name}/node.exe" PARENT_SCOPE)
    else()
        set(${out_var} "${QUIZ_NODE_DIR}/${node_name}/bin/node" PARENT_SCOPE)
    endif()
endfunction()

function(quiz_fetch_node)
    quiz_choose_node()
    quiz_add_archive("${QUIZ_NODE_DIR}" ${node_hash}
        "https://nodejs.org/dist/v${QUIZ_NODE_VERSION}/${node_name}.${node_type}")
    quiz_fetch("Node.js ${QUIZ_NODE_VERSION}" "${QUIZ_NODE_DIR}")
endfunction()

# Emscripten, with the Python that its own installer would add. On Linux it uses
# the system's Python, as that installer has none for it.
function(quiz_fetch_emscripten)
    # First, because a function also sees the archives that its caller added.
    quiz_fetch_node()
    quiz_node_program(node)

    set(folder "${QUIZ_EMSCRIPTEN_DIR}")
    set(site "https://storage.googleapis.com/webassembly/emscripten-releases-builds")
    # What emscripten-releases-tags.json in the emsdk repository says for this version.
    set(release 6eae703422b3962d1ed75e15f728ece57aad6bd6)
    set(python python-3.13.3-0)
    set(computer "${CMAKE_HOST_SYSTEM_NAME} ${CMAKE_HOST_SYSTEM_PROCESSOR}")
    if(computer STREQUAL "Darwin arm64")
        quiz_add_archive("${folder}" 34a2b349a6f1542241fb11abd5c7bd7ce89330183d764f620bb59f7264a1cf1d "${site}/mac/${release}/wasm-binaries-arm64.tar.xz")
        quiz_add_archive("${folder}" 2b0899d7ade9463b0c909ef23aeea27546a4f412637998d817a49718bc2bac19 "${site}/deps/${python}-macos-arm64.tar.gz")
    elseif(computer STREQUAL "Darwin x86_64")
        quiz_add_archive("${folder}" 52640186e373b9f15749d17a7b83b5c961bafe15c69229400c08b81f04528d1e "${site}/mac/${release}/wasm-binaries.tar.xz")
        quiz_add_archive("${folder}" d3f30e1b78354d6f74fae951175dc2bd22b386aafeab13edd6ac7c9613b0d33c "${site}/deps/${python}-macos-x86_64.tar.gz")
    elseif(computer MATCHES "^Linux (x86_64|AMD64)$")
        quiz_add_archive("${folder}" 6b95750efacf09cc868ea2c8a3889529704c75acd04c5dcde03293b7aa56b002 "${site}/linux/${release}/wasm-binaries.tar.xz")
    elseif(computer MATCHES "^Linux (aarch64|arm64)$")
        quiz_add_archive("${folder}" 922e4fe6fbbcb0e303be8fb429f5ff2264c00c79e5b7f34a988df542d56a3669 "${site}/linux/${release}/wasm-binaries-arm64.tar.xz")
    else()
        message(FATAL_ERROR "The web client can only be built on macOS and Linux, not on ${computer}.")
    endif()
    quiz_fetch("Emscripten ${QUIZ_EMSCRIPTEN_VERSION}" "${folder}")

    set(config "${folder}/.emscripten")
    if(NOT EXISTS "${config}")
        if(EXISTS "${folder}/${python}/bin/python3")
            set(python_program "${folder}/${python}/bin/python3")
        else()
            set(python_program python3)
        endif()
        # The programs of Emscripten are scripts that start Python. Make them
        # use this Python and these settings, also when another Emscripten is
        # set up in the terminal.
        file(GLOB programs "${folder}/install/emscripten/*")
        foreach(program IN LISTS programs)
            if(IS_DIRECTORY "${program}" OR program MATCHES "\\.[a-z]+$")
                continue()
            endif()
            file(READ "${program}" script)
            string(REPLACE "_EM_PY=$EMSDK_PYTHON" "_EM_PY='${python_program}'\nexport EM_CONFIG='${config}'" changed "${script}")
            if(NOT changed STREQUAL script)
                file(WRITE "${program}" "${changed}")
            endif()
        endforeach()
        # Qt looks for EMSCRIPTEN_ROOT in this file, and expects it to be written like this.
        file(WRITE "${config}"
            "emsdk_path = '${folder}'\n"
            "NODE_JS = '${node}'\n"
            "LLVM_ROOT = emsdk_path + '/install/bin'\n"
            "BINARYEN_ROOT = emsdk_path + '/install'\n"
            "EMSCRIPTEN_ROOT = emsdk_path + '/install/emscripten'\n")
    endif()
endfunction()
