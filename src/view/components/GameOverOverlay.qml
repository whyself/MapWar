import QtQuick
import QtQuick.Controls

Rectangle {
    id: overlay
    required property int deathCount
    signal respawnRequested()

    color: Qt.rgba(80 / 255, 0, 0, 0.42)

    Column {
        anchors.centerIn: parent
        spacing: 18

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#ffe1df"
            font.pixelSize: 34
            text: "你已阵亡"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#ffd0cc"
            font.pixelSize: 18
            text: "死亡次数：" + overlay.deathCount
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 168
            height: 48
            text: "原地重生"
            onClicked: overlay.respawnRequested()
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            color: "#f4c7c3"
            font.pixelSize: 13
            text: "满血复活并获得 2 秒保护"
        }
    }
}
