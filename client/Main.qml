import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

ApplicationWindow {
    id: window

    property string defaultServer: "localhost"

    width: 720
    height: 560
    minimumWidth: 340
    minimumHeight: 460
    visible: true
    title: qsTr("Quiz")
    color: Theme.background

    GameClient {
        id: gameClient
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: {
            switch (gameClient.state) {
            case GameClient.State.Disconnected:
                return 0
            case GameClient.State.Playing:
                return 2
            default:
                return 1
            }
        }

        ConnectPage {
            client: gameClient
            defaultServer: window.defaultServer
            focus: true
        }
        WaitingPage {
            client: gameClient
        }
        GamePage {
            client: gameClient
        }
    }
}
