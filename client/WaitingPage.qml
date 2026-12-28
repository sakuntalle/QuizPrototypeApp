import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root

    required property GameClient client

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 400)
        spacing: 20

        BusyIndicator {
            Layout.alignment: Qt.AlignHCenter
            palette.dark: Theme.accent
            running: root.visible
        }
        Text {
            Layout.fillWidth: true
            text: root.client.state === GameClient.State.Connecting ? qsTr("Connecting…") : qsTr("Waiting for another player…")
            color: Theme.text
            font.pixelSize: 18
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
        }
        QuizButton {
            Layout.alignment: Qt.AlignHCenter
            primary: false
            text: qsTr("Cancel")
            onClicked: root.client.leave()
        }
    }
}
