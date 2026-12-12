// 可复用的面板外框组件，统一处理眉题、标题、徽标、强调色和玻璃质感背景。
//
import QtQuick

Item {
    id: panel

    property string eyebrow: ""
    property string title: ""
    property string badgeText: ""
    property color accent: "#5FE5FF"
    property real glassOpacity: 0.66
    property color surfaceTop: "#101B29"
    property color surfaceBottom: "#07111D"
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"
    property int contentMargins: 11
    default property alias contentData: content.data

    Rectangle {
        id: armourShell
        anchors.fill: parent
        radius: 8
        border.width: 1
        border.color: Qt.rgba(panel.accent.r, panel.accent.g, panel.accent.b, 0.48)
        gradient: Gradient {
            GradientStop { position: 0.0; color: panel.surfaceTop }
            GradientStop { position: 1.0; color: panel.surfaceBottom }
        }
        opacity: panel.glassOpacity

        Rectangle {
            anchors.fill: parent
            anchors.margins: 4
            radius: 5
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(234 / 255, 244 / 255, 250 / 255, 0.13)
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 3
            radius: 2
            color: panel.accent
            opacity: 0.88
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 7
            anchors.rightMargin: 7
            height: 1
            color: "#EAF4FA"
            opacity: 0.30
        }
    }

    Item {
        id: header
        visible: panel.title.length > 0 || panel.eyebrow.length > 0
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: panel.contentMargins + 3
        anchors.rightMargin: panel.contentMargins
        anchors.topMargin: 6
        height: 23

        Column {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: -2
            Text {
                visible: panel.eyebrow.length > 0
                text: panel.eyebrow
                color: panel.accent
                font.family: panel.fontFamily
                font.pixelSize: 9
                font.letterSpacing: 1.6
            }
            Text {
                text: panel.title
                color: "#EAF4FA"
                font.family: panel.fontFamily
                font.pixelSize: 16
                font.weight: Font.Black
                style: Text.Outline
                styleColor: "#07111D"
            }
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: panel.badgeText
            color: panel.accent
            font.family: panel.fontFamily
            font.pixelSize: 11
            font.weight: Font.DemiBold
            font.letterSpacing: 0.6
        }
    }

    Rectangle {
        visible: header.visible
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: panel.contentMargins
        anchors.rightMargin: panel.contentMargins
        anchors.topMargin: 33
        height: 1
        color: panel.accent
        opacity: 0.28
    }

    Item {
        id: content
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.leftMargin: panel.contentMargins
        anchors.rightMargin: panel.contentMargins
        anchors.topMargin: header.visible ? 38 : panel.contentMargins
        anchors.bottomMargin: panel.contentMargins
    }
}
