// 统一菜单和设置区域外观的 Qt GroupBox 样式组件。
//
import QtQuick
import QtQuick.Controls

GroupBox {
    id: control

    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    font.family: fontFamily
    leftPadding: 18
    rightPadding: 18
    topPadding: 42
    bottomPadding: 18

    label: MetalText {
        x: control.leftPadding
        y: 12
        width: control.availableWidth
        text: control.title
        color: "#D8F7FF"
        font.family: control.fontFamily
        font.pixelSize: 13
        font.weight: Font.DemiBold
        font.letterSpacing: 0.8
        elide: Text.ElideRight
        glowEnabled: false
        z: 2
    }

    background: Rectangle {
        y: 4
        height: control.height - 4
        radius: 9
        color: Qt.rgba(6 / 255, 16 / 255, 27 / 255, 0.86)
        border.width: 1
        border.color: "#31566B"

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            anchors.topMargin: 35
            height: 1
            color: Qt.rgba(95 / 255, 229 / 255, 255 / 255, 0.34)
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 3
            radius: parent.radius
            color: "#5FE5FF"
            opacity: 0.62
        }
    }
}
