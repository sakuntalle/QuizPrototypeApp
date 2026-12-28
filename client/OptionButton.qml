import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// One of the possible answers to a question.
Button {
    id: button

    property int answerState: GameClient.AnswerState.None

    readonly property bool isRight: answerState === GameClient.AnswerState.Right
    readonly property bool isWrong: answerState === GameClient.AnswerState.Wrong
    readonly property color markColor: isRight ? Theme.right : isWrong ? Theme.wrong : Theme.accent

    implicitHeight: Math.max(56, implicitContentHeight + topPadding + bottomPadding)
    padding: 14
    font.pixelSize: 16

    contentItem: RowLayout {
        spacing: 10

        Text {
            Layout.fillWidth: true
            text: button.text
            font: button.font
            color: Theme.text
            wrapMode: Text.Wrap
        }
        // Not only a colour, for players who can't tell red from green.
        Text {
            visible: button.isRight || button.isWrong
            text: button.isRight ? "✓" : "✗"
            font.pixelSize: 18
            font.weight: Font.Bold
            color: button.markColor
        }
    }

    background: Rectangle {
        radius: Theme.radius
        color: button.isRight ? Theme.rightSurface
            : button.isWrong ? Theme.wrongSurface
            : button.enabled && (button.hovered || button.down) ? Theme.hovered
            : Theme.surface
        border.width: button.visualFocus || button.answerState !== GameClient.AnswerState.None ? 2 : 1
        border.color: button.answerState !== GameClient.AnswerState.None || button.visualFocus ? button.markColor : Theme.border
    }
}
