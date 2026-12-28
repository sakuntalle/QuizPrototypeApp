import QtQuick
import QtQuick.Controls.Basic

Button {
    id: button

    // The main action of a screen is filled with colour, the others are not.
    property bool primary: true

    implicitHeight: 42
    leftPadding: 20
    rightPadding: 20
    font.pixelSize: 15
    font.weight: Font.DemiBold
    opacity: enabled ? 1 : 0.5

    contentItem: Text {
        text: button.text
        font: button.font
        color: button.primary ? Theme.accentText : Theme.mutedText
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }

    background: Rectangle {
        radius: Theme.radius
        color: button.primary
            ? (button.hovered || button.down ? Theme.accentHovered : Theme.accent)
            : (button.hovered || button.down ? Theme.hovered : "transparent")
        border.width: button.visualFocus ? 2 : 0
        border.color: button.primary ? Theme.text : Theme.accent
    }
}
