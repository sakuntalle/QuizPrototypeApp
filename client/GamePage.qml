import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root

    required property GameClient client

    readonly property bool answered: client.answerState === GameClient.AnswerState.Correct
        || client.answerState === GameClient.AnswerState.Incorrect

    // Scrolls when a long question doesn't fit in a small window.
    Flickable {
        id: scroll

        anchors.fill: parent
        contentHeight: content.implicitHeight + 48
        boundsBehavior: Flickable.StopAtBounds

        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: content

            x: (scroll.width - width) / 2
            y: Math.max(24, (scroll.height - implicitHeight) / 2)
            width: Math.min(scroll.width - 48, 560)
            spacing: 20

            QuizText {
                Layout.fillWidth: true
                visible: text !== ""
                text: root.client.opponents.length > 0 ? qsTr("Playing against %1").arg(root.client.opponents.join(", ")) : ""
                color: Theme.mutedText
                font.pixelSize: 14
            }
            QuizText {
                Layout.fillWidth: true
                visible: text !== ""
                text: root.client.leftOpponents.length > 0 ? qsTr("%1 left the game").arg(root.client.leftOpponents.join(", ")) : ""
                color: Theme.mutedText
                font.pixelSize: 14
                font.italic: true
            }

            QuizText {
                Layout.fillWidth: true
                Layout.bottomMargin: 4
                text: root.client.question
                font.pixelSize: 24
                font.weight: Font.DemiBold
            }

            GridLayout {
                Layout.fillWidth: true
                columns: content.width < 420 ? 1 : 2
                uniformCellWidths: true
                columnSpacing: 12
                rowSpacing: 12

                Repeater {
                    model: root.client.options

                    OptionButton {
                        required property int index
                        required property string modelData

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        text: modelData
                        answerState: index === root.client.chosenOption ? root.client.answerState : GameClient.AnswerState.None
                        enabled: root.client.answerState !== GameClient.AnswerState.Checking
                            && root.client.answerState !== GameClient.AnswerState.Correct
                        onClicked: root.client.answer(index)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true

                QuizText {
                    Layout.fillWidth: true
                    text: !root.answered ? ""
                        : root.client.answerState === GameClient.AnswerState.Correct ? qsTr("That's right!") : qsTr("That's wrong.")
                    color: root.client.answerState === GameClient.AnswerState.Correct ? Theme.right : Theme.wrong
                    font.pixelSize: 17
                    font.weight: Font.DemiBold
                }
                QuizButton {
                    primary: false
                    text: qsTr("Leave game")
                    onClicked: root.client.leave()
                }
            }
        }
    }
}
