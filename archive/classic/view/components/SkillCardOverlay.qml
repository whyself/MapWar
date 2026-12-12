// 协调三选一卡牌升级：负责揭示时序、键盘选择、确认，以及进化卡的跳过操作。
//
import QtQuick
import QtQuick.Controls

Rectangle {
    id: overlay

    required property var cards
    property int revealEpoch: 0
    property int selectedIndex: -1
    property int selectedOptionId: -1
    property int selectionPhase: 0
    property bool inputLocked: false
    property real presentationOpacity: 1
    property string presentedChoiceKey: ""
    readonly property bool isEvolutionDraw: cards.length > 0 && cards[0].isEvolution
    readonly property string uiFontFamily: bundledUiFont.status === FontLoader.Ready
        && bundledUiFont.name.length > 0 ? bundledUiFont.name
        : (Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "Noto Sans CJK SC")

    signal cardChosen(int optionId)
    signal skipChosen()

    color: Qt.rgba(2 / 255, 8 / 255, 15 / 255, 0.78)

    FontLoader {
        id: bundledUiFont
        source: "../assets/fonts/NotoSansSC-VF.ttf"
    }

    function resetPresentation() {
        selectionAnimation.stop()
        skipAnimation.stop()
        selectedIndex = -1
        selectedOptionId = -1
        selectionPhase = 0
        inputLocked = false
        presentationOpacity = 1
        revealEpoch += 1
    }

    function choiceKey() {
        var parts = []
        for (var index = 0; index < cards.length; ++index) {
            parts.push(String(cards[index].id) + ":"
                       + String(cards[index].selectable) + ":"
                       + String(cards[index].isEvolution))
        }
        return parts.join("|")
    }

    function syncPresentation() {
        if (!visible) return
        var nextKey = choiceKey()
        if (nextKey === presentedChoiceKey) return
        presentedChoiceKey = nextKey
        resetPresentation()
    }

    function requestSelection(cardIndex, optionId) {
        if (inputLocked || cardIndex < 0 || cardIndex >= cards.length
                || !cards[cardIndex].selectable) {
            return
        }
        inputLocked = true
        selectedIndex = cardIndex
        selectedOptionId = optionId
        selectionPhase = 1
        selectionAnimation.restart()
    }

    function requestSkip() {
        if (inputLocked || !isEvolutionDraw) return
        inputLocked = true
        skipAnimation.restart()
    }

    onCardsChanged: Qt.callLater(syncPresentation)
    onVisibleChanged: {
        if (visible) {
            presentedChoiceKey = ""
            Qt.callLater(syncPresentation)
        } else {
            presentedChoiceKey = ""
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: parent.height * 0.34
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.92) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: parent.height * 0.28
        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.92) }
        }
    }

    Item {
        id: uiCanvas
        width: 960
        height: 640
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: Math.min(overlay.width / width, overlay.height / height)
        opacity: overlay.presentationOpacity

        Behavior on opacity {
            NumberAnimation { duration: 160; easing.type: Easing.InOutCubic }
        }

        Repeater {
            model: 12
            Rectangle {
                required property int index
                x: 34 + ((index * 79) % 880)
                y: 96 + ((index * 113) % 470)
                width: index % 3 === 0 ? 18 : 11
                height: 1
                rotation: -38 + (index % 5) * 19
                color: index % 2 === 0 ? "#5FE5FF" : "#718CF4"
                opacity: 0.12 + (index % 4) * 0.035
            }
        }

        Item {
            id: heading
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.topMargin: 48
            height: 92
            opacity: overlay.selectionPhase >= 2 ? 0 : 1
            y: overlay.selectionPhase >= 2 ? -12 : 0

            Behavior on opacity { NumberAnimation { duration: 150 } }
            Behavior on y { NumberAnimation { duration: 150; easing.type: Easing.InCubic } }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                text: "ICE SEA ARMORY  //  LOADOUT"
                color: "#5FE5FF"
                font.family: overlay.uiFontFamily
                font.pixelSize: 11
                font.letterSpacing: 2.2
            }

            MetalText {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: parent.top
                anchors.topMargin: 18
                text: overlay.isEvolutionDraw ? "终极进化选择" : "战术模块选择"
                color: "#EAF4FA"
                font.family: overlay.uiFontFamily
                font.pixelSize: 31
                font.weight: Font.Bold
                horizontalAlignment: Text.AlignHCenter
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                height: 20
                spacing: 12
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 82
                    height: 1
                    color: "#5FE5FF"
                    opacity: 0.58
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "悬浮抽出模块  ·  点击确认  ·  1 / 2 / 3 快捷选择"
                    color: "#93AFC0"
                    font.family: overlay.uiFontFamily
                    font.pixelSize: 11
                }
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 82
                    height: 1
                    color: "#5FE5FF"
                    opacity: 0.58
                }
            }
        }

        Row {
            id: cardRow
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 166
            spacing: 18

            Repeater {
                model: overlay.cards

                IceSkillCard {
                    required property int index
                    required property var modelData
                    cardData: modelData
                    cardIndex: index
                    revealEpoch: overlay.revealEpoch
                    selectionPhase: overlay.selectionPhase
                    selectedIndex: overlay.selectedIndex
                    fontFamily: overlay.uiFontFamily
                    onSelectionRequested: (cardIndex, optionId) =>
                        overlay.requestSelection(cardIndex, optionId)
                }
            }
        }

        Button {
            id: skipButton
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: cardRow.bottom
            anchors.topMargin: 24
            width: 190
            height: 46
            visible: overlay.isEvolutionDraw
            enabled: !overlay.inputLocked
            hoverEnabled: true
            text: "跳过本次进化"
            onClicked: overlay.requestSkip()

            background: Rectangle {
                radius: 7
                color: skipButton.down ? "#17364A"
                    : (skipButton.hovered ? "#10293B" : "#081521")
                border.width: skipButton.activeFocus ? 2 : 1
                border.color: skipButton.hovered || skipButton.activeFocus
                    ? "#5FE5FF" : "#405B6C"

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 1
                    height: 1
                    color: "#EAF4FA"
                    opacity: 0.20
                }
            }

            contentItem: MetalText {
                text: skipButton.text
                color: skipButton.enabled ? "#C6D7E1" : "#667985"
                font.family: overlay.uiFontFamily
                font.pixelSize: 14
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 18
            text: overlay.isEvolutionDraw
                ? "终极模块可跳过，本次机会不会返还"
                : "选择后立即装配至当前作战核心"
            color: "#607C8D"
            font.family: overlay.uiFontFamily
            font.pixelSize: 10
            font.letterSpacing: 0.8
        }
    }

    SequentialAnimation {
        id: selectionAnimation
        PauseAnimation { duration: 185 }
        ScriptAction { script: overlay.selectionPhase = 2 }
        PauseAnimation { duration: 175 }
        ScriptAction { script: overlay.cardChosen(overlay.selectedOptionId) }
    }

    SequentialAnimation {
        id: skipAnimation
        NumberAnimation { target: overlay; property: "presentationOpacity"; from: 1; to: 0; duration: 160; easing.type: Easing.InCubic }
        ScriptAction { script: overlay.skipChosen() }
    }
}
