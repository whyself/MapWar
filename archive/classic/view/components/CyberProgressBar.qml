// 可复用的动画进度条，支持延迟显示的受伤尾迹和可配置颜色。
//
import QtQuick

Item {
    id: bar

    property real from: 0
    property real to: 1
    property real value: 0
    property real damageTailValue: value
    property color fillColor: "#5FE5FF"
    property color fillEndColor: "#718CF4"
    property color tailColor: "#EAF4FA"
    property bool segmented: false
    readonly property real ratio: Math.max(0, Math.min(1,
        (value - from) / Math.max(0.001, to - from)))
    readonly property real tailRatio: Math.max(0, Math.min(1,
        (damageTailValue - from) / Math.max(0.001, to - from)))

    implicitWidth: 120
    implicitHeight: 10

    Rectangle {
        anchors.fill: parent
        radius: Math.min(3, height / 2)
        color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.88)
        border.width: 1
        border.color: Qt.rgba(234 / 255, 244 / 255, 250 / 255, 0.22)
        clip: true

        Rectangle {
            id: tailFill
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width * bar.tailRatio
            color: bar.tailColor
            opacity: 0.58

            Behavior on width {
                NumberAnimation { duration: 380; easing.type: Easing.OutCubic }
            }
        }

        Rectangle {
            id: energyFill
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width * bar.ratio
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: bar.fillColor }
                GradientStop { position: 1.0; color: bar.fillEndColor }
            }

            Behavior on width {
                NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 1
                color: "#EAF4FA"
                opacity: 0.52
            }
        }

        Repeater {
            model: bar.segmented ? 9 : 0
            Rectangle {
                required property int index
                x: (index + 1) * parent.width / 10
                y: 1
                width: 1
                height: parent.height - 2
                color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.34)
            }
        }
    }
}
