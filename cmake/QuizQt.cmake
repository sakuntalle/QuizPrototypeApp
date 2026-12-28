# Finds Qt, for the client and its tests.

find_package(Qt6 6.8 COMPONENTS Core Gui Quick QuickTest Test WebSockets)
if(NOT Qt6_FOUND)
    message(FATAL_ERROR
        "The client needs Qt 6.8 or later, with the Qt WebSockets module. Pass "
        "-DCMAKE_PREFIX_PATH=<Qt folder>, for example ~/Qt/6.12.1/macos, or "
        "-DQUIZ_BUILD_CLIENT=OFF to build only the server.")
endif()
qt_standard_project_setup(REQUIRES 6.8)
