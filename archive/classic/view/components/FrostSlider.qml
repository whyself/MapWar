// 音量和难度设置使用的样式化滑块，同时保留 Qt 原生键鼠行为。
//
import QtQuick
import QtQuick.Controls

Slider {
    id: control

    implicitWidth: 220
    implicitHeight: 34

    background: Rectangle {
        x: control.leftPadding
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: control.availableWidth
        height: 6
        radius: 3
        color: "#142C3C"
        border.width: 1
        border.color: "#35566A"

        Rectangle {
            width: control.visualPosition * parent.width
            height: parent.height
            radius: parent.radius
            color: "#5FE5FF"
        }
    }

    handle: Rectangle {
        x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
        y: control.topPadding + control.availableHeight / 2 - height / 2
        width: 20
        height: 20
        radius: 10
        color: control.pressed ? "#BCEFFC" : "#EAF4FA"
        border.width: 2
        border.color: control.activeFocus ? "#5FE5FF" : "#6FCFE6"
    }
}
