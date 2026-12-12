// 带描边和阴影效果的文字基础组件，统一冰霜金属风格。
//
import QtQuick
import QtQuick.Effects

Item {
    id: control

    property string text: ""
    property font font: Qt.font({ family: "Noto Sans SC", pixelSize: 16 })
    property color color: "#D7E4EB"
    property color outlineColor: "#06101B"
    property int horizontalAlignment: Text.AlignLeft
    property int verticalAlignment: Text.AlignVCenter
    property int wrapMode: Text.NoWrap
    property int elide: Text.ElideNone
    property real lineHeight: 1.0
    property int maximumLineCount: 2147483647
    property bool glowEnabled: false

    implicitWidth: outlineText.implicitWidth
    implicitHeight: outlineText.implicitHeight

    Text {
        id: outlineText
        anchors.fill: parent
        text: control.text
        font: control.font
        color: Qt.darker(control.color, 1.18)
        style: Text.Outline
        styleColor: control.outlineColor
        horizontalAlignment: control.horizontalAlignment
        verticalAlignment: control.verticalAlignment
        wrapMode: control.wrapMode
        elide: control.elide
        lineHeight: control.lineHeight
        maximumLineCount: control.maximumLineCount
    }

    Text {
        id: maskText
        anchors.fill: parent
        text: control.text
        font: control.font
        color: "white"
        horizontalAlignment: control.horizontalAlignment
        verticalAlignment: control.verticalAlignment
        wrapMode: control.wrapMode
        elide: control.elide
        lineHeight: control.lineHeight
        maximumLineCount: control.maximumLineCount
        visible: false
        layer.enabled: true
    }

    Rectangle {
        id: metalGradient
        anchors.fill: parent
        visible: false
        layer.enabled: true
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(control.color, 1.42) }
            GradientStop { position: 0.36; color: Qt.lighter(control.color, 1.16) }
            GradientStop { position: 0.52; color: control.color }
            GradientStop { position: 0.68; color: Qt.darker(control.color, 1.16) }
            GradientStop { position: 1.0; color: Qt.darker(control.color, 1.38) }
        }
    }

    MultiEffect {
        anchors.fill: parent
        source: metalGradient
        maskEnabled: true
        maskSource: maskText
        shadowEnabled: control.glowEnabled
        shadowColor: "#5FE5FF"
        shadowOpacity: control.glowEnabled ? 0.22 : 0.0
        shadowBlur: 0.42
        shadowHorizontalOffset: 0
        shadowVerticalOffset: 0
    }
}
