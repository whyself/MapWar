// 单张技能卡视觉组件，负责分阶段翻牌/选择动画并发出激活信号。
//
import QtQuick
import QtQuick.Controls

Item {
    id: card

    required property var cardData
    required property int cardIndex
    property int revealEpoch: 0
    property int selectionPhase: 0
    property int selectedIndex: -1
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    readonly property bool isSelected: selectedIndex === cardIndex
    readonly property bool canInteract: revealComplete && selectionPhase === 0
        && cardData.selectable
    readonly property color accentColor: cardData.isEvolution
        ? "#D9B866" : accentFor(cardData.accentKey)
    readonly property color accentSoft: cardData.isEvolution
        ? "#FFF0BE" : softFor(cardData.accentKey)
    readonly property color secondaryColor: cardData.isEvolution
        ? "#EAF4FA" : secondaryFor(cardData.accentKey)
    readonly property color surfaceTop: cardData.isEvolution
        ? "#2D2A22" : surfaceFor(cardData.accentKey, true)
    readonly property color surfaceBottom: cardData.isEvolution
        ? "#0E0D0A" : surfaceFor(cardData.accentKey, false)

    property bool faceVisible: false
    property bool revealComplete: false
    property real flipAngle: 0
    property real revealOpacity: 0
    property real revealOffset: 34
    property real revealScale: 0.91

    signal selectionRequested(int cardIndex, int optionId)

    width: 248
    height: 326
    transformOrigin: Item.Center
    opacity: selectionPhase > 0 && !isSelected ? 0
        : (selectionPhase >= 2 && isSelected ? 0 : 1)
    y: selectionPhase > 0
        ? (isSelected ? (selectionPhase >= 2 ? -30 : -14) : 32)
        : (mouseArea.containsMouse && canInteract ? -11 : 0)
    scale: selectionPhase > 0
        ? (isSelected ? (selectionPhase >= 2 ? 1.14 : 1.065) : 0.92)
        : (mouseArea.pressed && canInteract ? 0.985
           : (mouseArea.containsMouse && canInteract ? 1.025 : 1.0))

    function accentFor(key) {
        switch (key) {
        case "vitality": return "#FF7198"
        case "guard": return "#E2C66F"
        case "toxin": return "#62E6A7"
        case "blast": return "#FF965C"
        case "summon": return "#D9B866"
        default: return "#5FE5FF"
        }
    }

    function softFor(key) {
        switch (key) {
        case "vitality": return "#FFB1C5"
        case "guard": return "#FFF0AF"
        case "toxin": return "#ACFFD5"
        case "blast": return "#FFD0AA"
        case "summon": return "#FFF0BE"
        default: return "#A9F5FF"
        }
    }

    function secondaryFor(key) {
        switch (key) {
        case "vitality": return "#EAF4FA"
        case "guard": return "#FFF3C4"
        case "toxin": return "#9FE8FF"
        case "blast": return "#FFE0C7"
        case "summon": return "#EAF4FA"
        default: return "#718CF4"
        }
    }

    function surfaceFor(key, top) {
        switch (key) {
        case "vitality": return top ? "#351727" : "#100812"
        case "guard": return top ? "#302A17" : "#0E0C08"
        case "toxin": return top ? "#123326" : "#07120E"
        case "blast": return top ? "#382014" : "#120A07"
        case "summon": return top ? "#302919" : "#0E0C08"
        default: return top ? "#123143" : "#061019"
        }
    }

    function runeCode(key) {
        switch (key) {
        case "guard": return "G"
        case "toxin": return "T"
        case "blast": return "X"
        case "vitality": return "V"
        case "summon": return "R"
        default: return "D"
        }
    }

    function restartReveal() {
        revealAnimation.stop()
        faceVisible = false
        revealComplete = false
        flipAngle = 0
        revealOpacity = 0
        revealOffset = 34
        revealScale = 0.91
        revealAnimation.start()
    }

    onRevealEpochChanged: restartReveal()
    Component.onCompleted: restartReveal()

    Behavior on opacity {
        NumberAnimation { duration: 175; easing.type: Easing.InCubic }
    }
    Behavior on y {
        NumberAnimation { duration: 175; easing.type: Easing.OutCubic }
    }
    Behavior on scale {
        NumberAnimation { duration: 150; easing.type: Easing.OutCubic }
    }

    Item {
        id: revealLayer
        anchors.fill: parent
        opacity: card.revealOpacity
        y: card.revealOffset
        scale: card.revealScale
        transformOrigin: Item.Center
        transform: Rotation {
            origin.x: revealLayer.width / 2
            origin.y: revealLayer.height / 2
            axis { x: 0; y: 1; z: 0 }
            angle: card.flipAngle
        }

        Rectangle {
            id: shell
            anchors.fill: parent
            radius: 12
            clip: true
            opacity: card.cardData.selectable ? 1.0 : 0.72
            border.width: card.isSelected && card.selectionPhase > 0 ? 2 : 1
            border.color: card.isSelected && card.selectionPhase > 0
                ? card.accentSoft
                : (mouseArea.containsMouse && card.canInteract
                   ? card.accentSoft : Qt.rgba(card.accentColor.r,
                                               card.accentColor.g,
                                               card.accentColor.b, 0.72))
            gradient: Gradient {
                GradientStop { position: 0.0; color: card.surfaceTop }
                GradientStop { position: 0.48; color: Qt.darker(card.surfaceTop, 1.28) }
                GradientStop { position: 1.0; color: card.surfaceBottom }
            }

            Rectangle {
                anchors.fill: parent
                anchors.margins: 5
                radius: 9
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(card.secondaryColor.r,
                    card.secondaryColor.g, card.secondaryColor.b, 0.26)
            }

            Rectangle {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 4
                color: card.accentColor
                opacity: 0.9
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 2
                height: 1
                color: card.secondaryColor
                opacity: 0.42
            }

            Rectangle {
                id: cardScanLine
                x: 8
                y: 10
                width: parent.width - 16
                height: 2
                opacity: 0
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.18; color: Qt.rgba(card.accentColor.r, card.accentColor.g, card.accentColor.b, 0.34) }
                    GradientStop { position: 0.50; color: "#EAF4FA" }
                    GradientStop { position: 0.82; color: Qt.rgba(card.accentColor.r, card.accentColor.g, card.accentColor.b, 0.34) }
                    GradientStop { position: 1.0; color: "transparent" }
                }

                SequentialAnimation on y {
                    running: card.revealComplete && card.selectionPhase === 0
                    loops: Animation.Infinite
                    PauseAnimation { duration: 260 }
                    ParallelAnimation {
                        NumberAnimation {
                            from: 10
                            to: shell.height - 12
                            duration: 920
                            easing.type: Easing.InOutSine
                        }
                        SequentialAnimation {
                            NumberAnimation { target: cardScanLine; property: "opacity"; from: 0; to: 0.72; duration: 150 }
                            PauseAnimation { duration: 560 }
                            NumberAnimation { target: cardScanLine; property: "opacity"; from: 0.72; to: 0; duration: 210 }
                        }
                    }
                    PauseAnimation { duration: 760 }
                }
            }

            Item {
                id: cardBack
                visible: !card.faceVisible
                anchors.fill: parent

                Repeater {
                    model: 5
                    Rectangle {
                        required property int index
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 38 + index * 54
                        width: 148 - index * 12
                        height: 1
                        color: card.accentColor
                        opacity: 0.16
                    }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 92
                    height: 92
                    rotation: 45
                    radius: 9
                    color: Qt.rgba(8 / 255, 26 / 255, 40 / 255, 0.96)
                    border.width: 2
                    border.color: card.accentColor

                    Rectangle {
                        anchors.centerIn: parent
                        width: 54
                        height: 54
                        radius: 6
                        color: "transparent"
                        border.width: 1
                        border.color: "#EAF4FA"
                        opacity: 0.72
                    }
                }

                MetalText {
                    anchors.centerIn: parent
                    text: "MW"
                    color: "#EAF4FA"
                    font.family: card.fontFamily
                    font.pixelSize: 20
                    font.weight: Font.Bold
                    font.letterSpacing: 1.5
                    horizontalAlignment: Text.AlignHCenter
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 24
                    text: "ICE SEA ARMORY"
                    color: card.accentSoft
                    font.family: card.fontFamily
                    font.pixelSize: 10
                    font.letterSpacing: 2
                }
            }

            Item {
                id: cardFront
                visible: card.faceVisible
                anchors.fill: parent

                Row {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 18
                    anchors.rightMargin: 16
                    anchors.topMargin: 15
                    spacing: 8

                    Text {
                        text: card.cardData.tierLabel
                        color: "#B8CEDA"
                        font.family: card.fontFamily
                        font.pixelSize: 11
                        font.letterSpacing: 0.8
                    }
                }

                Text {
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.rightMargin: 16
                    anchors.topMargin: 15
                    text: card.cardData.isEvolution ? "EVOLVE" : "MODULE"
                    color: card.cardData.isEvolution ? "#EAF4FA" : "#6F8B9B"
                    font.family: card.fontFamily
                    font.pixelSize: 9
                    font.letterSpacing: 1.4
                }

                Item {
                    id: crest
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    anchors.topMargin: 53
                    width: 72
                    height: 72

                    Rectangle {
                        anchors.centerIn: parent
                        width: 50
                        height: 50
                        rotation: 45
                        radius: 7
                        color: Qt.rgba(card.accentColor.r, card.accentColor.g,
                                       card.accentColor.b, 0.13)
                        border.width: 1
                        border.color: card.accentColor
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: 62
                        height: 62
                        radius: 31
                        color: "transparent"
                        border.width: 1
                        border.color: Qt.rgba(card.secondaryColor.r,
                            card.secondaryColor.g, card.secondaryColor.b, 0.46)
                    }
                    MetalText {
                        anchors.centerIn: parent
                        text: card.runeCode(card.cardData.accentKey)
                        color: card.accentSoft
                        font.family: card.fontFamily
                        font.pixelSize: 25
                        font.weight: Font.Bold
                        horizontalAlignment: Text.AlignHCenter
                    }
                }

                MetalText {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: crest.bottom
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    anchors.topMargin: 10
                    height: 32
                    text: card.cardData.title
                    color: card.cardData.isEvolution ? "#EAF4FA" : card.accentSoft
                    font.family: card.fontFamily
                    font.pixelSize: 20
                    font.weight: Font.Bold
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: crest.bottom
                    anchors.topMargin: 49
                    width: 108
                    height: 1
                    color: card.accentColor
                    opacity: 0.6
                }

                Text {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: crest.bottom
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    anchors.topMargin: 61
                    height: 54
                    text: card.cardData.description
                    color: "#B8CEDA"
                    font.family: card.fontFamily
                    font.pixelSize: 13
                    lineHeight: 1.2
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignTop
                }

                Item {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 14
                    anchors.rightMargin: 14
                    anchors.bottomMargin: 14
                    height: 39

                    Text {
                        anchors.centerIn: parent
                        text: card.cardData.selectable
                            ? "选择" : "尚未解锁"
                        color: card.cardData.selectable ? "#EAF4FA" : "#71808A"
                        font.family: card.fontFamily
                        font.pixelSize: 14
                        font.weight: Font.Bold
                        style: Text.Outline
                        styleColor: "#07111D"

                        scale: mouseArea.containsMouse && card.canInteract ? 1.08 : 1.0
                        Behavior on scale {
                            NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                        }
                    }

                    Rectangle {
                        visible: card.cardData.selectable
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        width: mouseArea.containsMouse && card.canInteract ? 72 : 48
                        height: 1
                        color: card.accentColor
                        opacity: 0.72

                        Behavior on width {
                            NumberAnimation { duration: 140; easing.type: Easing.OutCubic }
                        }
                    }
                }

                Rectangle {
                    visible: !card.cardData.selectable
                    anchors.fill: parent
                    radius: shell.radius
                    color: Qt.rgba(3 / 255, 10 / 255, 17 / 255, 0.50)

                    Column {
                        anchors.centerIn: parent
                        spacing: 6
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "LOCKED"
                            color: "#8B9AA4"
                            font.family: card.fontFamily
                            font.pixelSize: 12
                            font.letterSpacing: 2
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "需先解锁基础技能"
                            color: "#A7B5BD"
                            font.family: card.fontFamily
                            font.pixelSize: 13
                        }
                    }
                }

                Rectangle {
                    id: hoverShine
                    visible: mouseArea.containsMouse && card.canInteract
                    x: -44
                    y: -20
                    width: 34
                    height: parent.height + 40
                    rotation: 12
                    color: card.secondaryColor
                    opacity: 0.14

                    SequentialAnimation on x {
                        running: hoverShine.visible
                        loops: Animation.Infinite
                        NumberAnimation {
                            from: -44
                            to: shell.width + 44
                            duration: 620
                            easing.type: Easing.InOutCubic
                        }
                        PauseAnimation { duration: 560 }
                    }
                }
            }

            Rectangle {
                visible: card.isSelected && card.selectionPhase > 0
                anchors.fill: parent
                radius: shell.radius
                color: card.accentColor
                opacity: card.selectionPhase === 1 ? 0.16 : 0.34

                Behavior on opacity { NumberAnimation { duration: 130 } }
            }
        }

        Rectangle {
            visible: card.isSelected && card.selectionPhase === 1
            anchors.centerIn: parent
            width: parent.width + 22
            height: parent.height + 22
            radius: 18
            color: "transparent"
            border.width: 2
            border.color: card.accentColor
            opacity: 0.62

            SequentialAnimation on scale {
                running: parent.visible
                loops: Animation.Infinite
                NumberAnimation { from: 0.96; to: 1.05; duration: 360; easing.type: Easing.OutCubic }
                NumberAnimation { from: 1.05; to: 0.96; duration: 360; easing.type: Easing.InCubic }
            }
        }
    }

    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        enabled: card.canInteract
        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: card.selectionRequested(card.cardIndex, card.cardData.id)
    }

    SequentialAnimation {
        id: revealAnimation
        PauseAnimation { duration: card.cardIndex * 70 }
        ParallelAnimation {
            NumberAnimation { target: card; property: "revealOpacity"; from: 0; to: 1; duration: 105; easing.type: Easing.OutCubic }
            NumberAnimation { target: card; property: "revealOffset"; from: 34; to: 0; duration: 125; easing.type: Easing.OutCubic }
            NumberAnimation { target: card; property: "revealScale"; from: 0.91; to: 1; duration: 125; easing.type: Easing.OutBack }
        }
        NumberAnimation { target: card; property: "flipAngle"; from: 0; to: 88; duration: 82; easing.type: Easing.InCubic }
        ScriptAction { script: card.faceVisible = true }
        NumberAnimation { target: card; property: "flipAngle"; from: 88; to: 0; duration: 118; easing.type: Easing.OutCubic }
        ScriptAction { script: card.revealComplete = true }
    }
}
