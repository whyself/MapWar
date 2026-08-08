import QtQuick
import QtQuick.Controls

Rectangle {
    id: overlay
    required property var cards
    signal cardChosen(int optionId)

    color: Qt.rgba(0, 0, 0, 0.58)

    Row {
        anchors.centerIn: parent
        spacing: 24
        Repeater {
            model: overlay.cards
            Rectangle {
                width: 260
                height: 176
                radius: 6
                color: "#1d271f"
                border.color: "#8fd694"
                Column {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 10
                    Text { color: "#dfffe2"; font.pixelSize: 16; text: (index + 1) + ". " + modelData.title }
                    Text {
                        width: parent.width
                        color: "#c6d6c8"
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                        text: modelData.description
                    }
                    Button {
                        width: parent.width
                        text: "选择"
                        onClicked: overlay.cardChosen(modelData.id)
                    }
                }
            }
        }
    }
}
