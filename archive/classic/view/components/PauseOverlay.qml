// 暂停弹窗，阻断游戏操作并发出继续或返回菜单信号。
//
import QtQuick
import QtQuick.Controls

Item {
    id: overlay

    width: 340
    height: 220

    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    signal resumeRequested()
    signal returnToMenuRequested()

    component PauseButton: Button {
        id: control
        property bool primary: false

        hoverEnabled: true
        height: 46

        contentItem: Text {
            text: control.text
            color: control.primary || control.hovered ? "#EAF4FA" : "#C7D7E0"
            font.family: overlay.fontFamily
            font.pixelSize: 15
            font.weight: Font.Black
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            style: Text.Outline
            styleColor: "#07111D"
        }

        background: Rectangle {
            radius: 7
            color: control.down ? "#164A61"
                : (control.hovered ? "#12384D" : "#091521")
            border.width: control.primary || control.hovered ? 2 : 1
            border.color: control.primary || control.hovered ? "#5FE5FF" : "#38566A"

            Rectangle {
                visible: control.primary
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 4
                radius: 2
                color: "#5FE5FF"
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -5
        radius: 12
        color: "transparent"
        border.width: 1
        border.color: "#5FE5FF"
        opacity: 0.18
    }

    CyberPanel {
        anchors.fill: parent
        eyebrow: ""
        title: "作战暂停"
        badgeText: ""
        accent: "#5FE5FF"
        glassOpacity: 0.93
        fontFamily: overlay.fontFamily
        contentMargins: 15

        Column {
            anchors.fill: parent
            spacing: 10

            Text {
                width: parent.width
                height: 24
                text: "战场时间已冻结"
                color: "#B8CEDA"
                font.family: overlay.fontFamily
                font.pixelSize: 13
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }

            PauseButton {
                width: parent.width
                primary: true
                text: "继续游戏"
                onClicked: overlay.resumeRequested()
            }

            PauseButton {
                width: parent.width
                text: "返回主菜单"
                onClicked: overlay.returnToMenuRequested()
            }
        }
    }
}
