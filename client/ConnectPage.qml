import QtQuick
import QtQuick.Layouts

FocusScope {
    id: root

    required property GameClient client

    function connectToServer() {
        root.client.connectToServer(serverField.text, nameField.text)
    }

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 340)
        spacing: 18

        ColumnLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: 6
            spacing: 4

            Text {
                text: qsTr("Quiz")
                color: Theme.text
                font.pixelSize: 32
                font.weight: Font.Bold
            }
            Text {
                Layout.fillWidth: true
                text: qsTr("Play against someone else, live.")
                color: Theme.mutedText
                font.pixelSize: 15
                wrapMode: Text.Wrap
            }
        }

        QuizField {
            id: nameField

            Layout.fillWidth: true
            label: qsTr("Your name")
            maximumLength: 32
            initialFocus: true
            onAccepted: root.connectToServer()
        }

        QuizField {
            id: serverField

            Layout.fillWidth: true
            label: qsTr("Server")
            text: "localhost"
            onAccepted: root.connectToServer()
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: problemText.implicitHeight + 20
            visible: root.client.problem !== ""
            radius: Theme.radius
            color: Theme.wrongSurface

            Text {
                id: problemText

                anchors.verticalCenter: parent.verticalCenter
                x: 12
                width: parent.width - 24
                text: root.client.problem
                color: Theme.wrong
                font.pixelSize: 14
                wrapMode: Text.Wrap
            }
        }

        QuizButton {
            Layout.alignment: Qt.AlignRight
            text: qsTr("Connect")
            onClicked: root.connectToServer()
        }
    }
}
