import QtQuick

Rectangle {
    width: 220
    height: 78
    radius: 6
    color: Qt.rgba(20 / 255, 28 / 255, 24 / 255, 0.92)
    border.color: "#8fd694"
    Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: "已暂停" }
}
