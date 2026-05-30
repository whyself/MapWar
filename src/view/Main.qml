import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    Rectangle {
        anchors.fill: parent
        color: "#1d2420"

        Text {
            anchors.centerIn: parent
            color: "white"
            text: "MapWar"
            font.pixelSize: 32
        }
    }
}
