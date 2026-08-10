// 可复用菜单按钮，支持图片标签、前后缀文字、焦点、悬停和按下状态。
//
import QtQuick
import QtQuick.Controls
import QtQuick.Shapes

Button {
    id: control

    property bool primary: false
    property bool compact: false
    property string leadingText: ""
    property string trailingText: ""
    property url labelSource: ""
    property real labelScale: 1.0
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"
    readonly property int sideSlotWidth: compact ? 14 : (primary ? 48 : 28)

    component ChevronIcon: Shape {
        id: icon
        property bool pointsLeft: false
        property color iconColor: "#B8CEDA"

        width: 14
        height: 14
        antialiasing: true

        ShapePath {
            strokeColor: icon.iconColor
            strokeWidth: 1.6
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            fillColor: "transparent"
            startX: icon.pointsLeft ? 9 : 5
            startY: 3
            PathLine { x: icon.pointsLeft ? 5 : 9; y: 7 }
            PathLine { x: icon.pointsLeft ? 9 : 5; y: 11 }
        }
    }

    hoverEnabled: true
    implicitHeight: compact ? 44 : (primary ? 58 : 50)
    leftPadding: compact ? 12 : 18
    rightPadding: compact ? 12 : 18

    background: Rectangle {
        id: buttonSurface
        radius: control.compact ? 6 : 7
        clip: true
        scale: control.down ? 0.985 : 1.0
        opacity: control.enabled ? 1.0 : 0.46
        border.width: control.activeFocus || (control.primary && control.hovered) ? 2 : 1
        border.color: control.activeFocus || control.primary
            ? "#5FE5FF" : (control.hovered ? "#82DDF2" : "#38566A")
        gradient: Gradient {
            GradientStop {
                position: 0
                color: control.down ? "#1B6078"
                    : (control.primary
                       ? (control.hovered ? "#1E607A" : "#164A61")
                       : (control.hovered ? "#153449" : "#0D1E2D"))
            }
            GradientStop {
                position: 1
                color: control.down ? "#10384A"
                    : (control.primary
                       ? (control.hovered ? "#0E3A50" : "#0B2939")
                       : (control.hovered ? "#0D2638" : "#091521"))
            }
        }

        Rectangle {
            anchors.fill: parent
            color: "#5FE5FF"
            opacity: control.primary && control.hovered ? 0.12 : 0

            Behavior on opacity {
                NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
            }
        }

        Rectangle {
            id: hoverSweep
            visible: control.primary && control.hovered
            x: -84
            anchors.verticalCenter: parent.verticalCenter
            width: 72
            height: parent.height * 1.8
            rotation: 16
            opacity: 0.90
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.48; color: Qt.rgba(234 / 255, 244 / 255, 250 / 255, 0.62) }
                GradientStop { position: 1.0; color: "transparent" }
            }

            SequentialAnimation on x {
                running: hoverSweep.visible
                loops: Animation.Infinite
                NumberAnimation {
                    from: -84
                    to: control.width + 84
                    duration: 520
                    easing.type: Easing.InOutCubic
                }
                PauseAnimation { duration: 460 }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: control.primary ? 4 : 2
            radius: parent.radius
            color: control.activeFocus || control.primary || control.hovered
                ? "#5FE5FF" : "#466276"
            opacity: control.enabled ? 1 : 0.35
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 1
            height: 1
            color: Qt.rgba(234 / 255, 244 / 255, 250 / 255,
                           control.primary ? 0.42 : 0.18)
        }

        Behavior on scale {
            NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
        }
    }

    contentItem: Item {
        implicitWidth: control.compact ? 88 : 220
        implicitHeight: control.compact ? 28 : (control.primary ? 38 : 32)

        Item {
            id: leftSlot
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: control.sideSlotWidth

            ChevronIcon {
                visible: control.leadingText.length > 0
                anchors.centerIn: parent
                pointsLeft: true
                iconColor: control.hovered || control.activeFocus ? "#5FE5FF" : "#B8CEDA"
            }
        }

        MetalText {
            id: label
            visible: control.labelSource.toString().length === 0
            anchors.centerIn: parent
            width: Math.max(0, parent.width - 2 * control.sideSlotWidth)
            text: control.text
            color: control.enabled ? "#EAF4FA" : "#8093A0"
            font.family: control.fontFamily
            font.pixelSize: control.compact ? 16 : (control.primary ? 18 : 16)
            font.weight: Font.DemiBold
            font.letterSpacing: control.primary ? 1.0 : 0.4
            outlineColor: control.primary ? "#163647" : "#06101A"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }

        Image {
            id: imageLabel
            visible: control.labelSource.toString().length > 0
            anchors.centerIn: parent
            width: Math.max(0, parent.width - 2 * control.sideSlotWidth)
            height: parent.height
            source: control.labelSource
            fillMode: Image.PreserveAspectFit
            horizontalAlignment: Image.AlignHCenter
            verticalAlignment: Image.AlignVCenter
            smooth: true
            mipmap: true
            opacity: control.enabled ? 1.0 : 0.52
            scale: control.labelScale

            Behavior on scale {
                NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
            }
        }

        Item {
            id: rightSlot
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: control.sideSlotWidth

            ChevronIcon {
                visible: control.trailingText === "›"
                anchors.centerIn: parent
                iconColor: control.hovered || control.activeFocus ? "#5FE5FF" : "#8DA9B8"
            }

            MetalText {
                visible: control.trailingText.length > 0 && control.trailingText !== "›"
                anchors.centerIn: parent
                text: control.trailingText
                color: control.primary || control.hovered ? "#5FE5FF" : "#8DA9B8"
                font.family: control.fontFamily
                font.pixelSize: control.primary ? 13 : 16
                font.weight: Font.DemiBold
                glowEnabled: false
            }
        }
    }
}
