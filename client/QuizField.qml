import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// A text field with its label above.
ColumnLayout {
    id: root

    required property string label
    property alias text: field.text
    property alias placeholderText: field.placeholderText
    property alias maximumLength: field.maximumLength
    property bool initialFocus: false

    signal accepted()

    spacing: 6

    QuizText {
        text: root.label
        color: Theme.mutedText
        font.pixelSize: 13
    }

    TextField {
        id: field

        Layout.fillWidth: true
        implicitHeight: 42
        leftPadding: 12
        rightPadding: 12
        focus: root.initialFocus
        font.pixelSize: 15
        color: Theme.text
        placeholderTextColor: Theme.mutedText
        selectionColor: Theme.accent
        selectedTextColor: Theme.accentText
        Accessible.name: root.label
        // Qt doesn't pass the names of fields on to browsers, only descriptions.
        Accessible.description: Qt.platform.os === "wasm" ? root.label : ""
        onAccepted: root.accepted()

        background: Rectangle {
            radius: Theme.radius
            color: Theme.surface
            border.width: field.activeFocus ? 2 : 1
            border.color: field.activeFocus ? Theme.accent : Theme.border
        }
    }
}
