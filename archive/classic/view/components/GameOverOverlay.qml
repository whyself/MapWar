// 死亡弹窗，展示本局结果并向 Main.qml 发出重生请求。
//
import QtQuick
import QtQuick.Controls

Item {
    id: overlay

    required property int deathCount
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    signal respawnRequested()

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(12 / 255, 3 / 255, 8 / 255, 0.64)
    }

    MouseArea {
        anchors.fill: parent
    }

    Rectangle {
        width: 370
        height: 230
        anchors.centerIn: parent
        radius: 13
        color: "transparent"
        border.width: 1
        border.color: "#FF596B"
        opacity: 0.22
    }

    CyberPanel {
        width: 360
        height: 220
        anchors.centerIn: parent
        eyebrow: ""
        title: "作战中断"
        badgeText: ""
        accent: "#FF596B"
        surfaceTop: "#2C0C13"
        surfaceBottom: "#110509"
        glassOpacity: 0.96
        fontFamily: overlay.fontFamily
        contentMargins: 15

        Column {
            anchors.fill: parent
            spacing: 11

            Item {
                width: parent.width
                height: 42

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    text: "你已阵亡"
                    color: "#FFE4E7"
                    font.family: overlay.fontFamily
                    font.pixelSize: 27
                    font.weight: Font.Black
                    style: Text.Outline
                    styleColor: "#07111D"
                }

            }

            Button {
                id: respawnButton
                width: parent.width
                height: 54
                hoverEnabled: true
                onClicked: overlay.respawnRequested()

                contentItem: Text {
                    text: "原地重生"
                    color: "#EAF4FA"
                    font.family: overlay.fontFamily
                    font.pixelSize: 17
                    font.weight: Font.Black
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    style: Text.Outline
                    styleColor: "#07111D"
                }

                background: Rectangle {
                    radius: 7
                    color: respawnButton.down ? "#671B28"
                        : (respawnButton.hovered ? "#551621" : "#350D15")
                    border.width: 2
                    border.color: "#FF596B"

                    Rectangle {
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        width: 4
                        radius: 2
                        color: "#FF596B"
                    }
                }
            }

            Item {
                width: parent.width
                height: 32

                Row {
                    anchors.centerIn: parent
                    spacing: 10

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 34
                        height: 1
                        color: "#FF596B"
                        opacity: 0.48
                    }

                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "满血复活  ·  2 秒伤害保护"
                        color: "#FFADB6"
                        font.family: overlay.fontFamily
                        font.pixelSize: 12
                        font.weight: Font.Bold
                    }

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 34
                        height: 1
                        color: "#FF596B"
                        opacity: 0.48
                    }
                }
            }
        }
    }
}
