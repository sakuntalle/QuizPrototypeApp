pragma Singleton

import QtQuick

// The colours of the app, following the light or dark mode of the system.
QtObject {
    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property color background: dark ? "#12141c" : "#f3f4f9"
    readonly property color surface: dark ? "#1d202c" : "#ffffff"
    readonly property color hovered: dark ? "#272b3a" : "#f0f0fc"
    readonly property color border: dark ? "#363b4e" : "#d9dbe7"
    readonly property color text: dark ? "#eef0f7" : "#1b1d29"
    readonly property color mutedText: dark ? "#a3a8bd" : "#5d6278"

    readonly property color accent: "#5652d9"
    readonly property color accentHovered: "#4743c4"
    readonly property color accentText: "#ffffff"

    readonly property color right: dark ? "#4cc38a" : "#18794e"
    readonly property color rightSurface: dark ? "#15332a" : "#e3f6ec"
    readonly property color wrong: dark ? "#ff8b8b" : "#c62a2f"
    readonly property color wrongSurface: dark ? "#3a1d24" : "#fdebec"

    readonly property int radius: 10
}
