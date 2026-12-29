import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// One of the possible answers to a question.
Button {
    id: button

    property int answerState: GameClient.AnswerState.None

    readonly property bool isCorrect: answerState === GameClient.AnswerState.Correct
    readonly property bool isIncorrect: answerState === GameClient.AnswerState.Incorrect
    readonly property color markColor: isCorrect ? Theme.right : isIncorrect ? Theme.wrong : Theme.accent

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
            visible: button.isCorrect || button.isIncorrect
            text: button.isCorrect ? "✓" : "✗"
            font.pixelSize: 18
            font.weight: Font.Bold
            color: button.markColor
        }
    }

    background: Rectangle {
        radius: Theme.radius
        color: button.isCorrect ? Theme.rightSurface
            : button.isIncorrect ? Theme.wrongSurface
            : button.enabled && (button.hovered || button.down) ? Theme.hovered
            : Theme.surface
        border.width: button.visualFocus || button.answerState !== GameClient.AnswerState.None ? 2 : 1
        border.color: button.answerState !== GameClient.AnswerState.None || button.visualFocus ? button.markColor : Theme.border
    }
}
