import QtQuick

Rectangle {
    id: deck
    required property var game
    color: "#d603101a"
    // A press from an outgoing card cannot claim the new card beneath it.
    Timer {
        id: pointerCooldown
        interval: 290
    }
    onVisibleChanged: if (!visible)
        pointerCooldown.stop()
    function selectByMouse(index, token) {
        if (pointerCooldown.running || deck.game.cards[index]?.id !== token)
            return;
        pointerCooldown.restart();
        deck.game.choose(index);
    }
    readonly property bool needsBase: evolution && game.cards.some(c => !c.isEvolution)
    readonly property bool evolution: !!game.stats.evolutionRound
    readonly property bool relic: !!game.cards[0]?.isRelic
    readonly property var hues: ["#ff8376", "#ffc46f", "#d5a0ff", "#ff9950", "#78ece6", "#7aefa9"]
    readonly property var names: ["vitality", "guard", "toxin", "blast", "mobility", "summon"]
    readonly property var hints: ["首领战每秒最多回 3% 生命", "自动格挡并反弹伤害", "攻击附毒，持续 5 秒", "按 E 放置，0.65 秒后引爆", "空格 + 方向键 · 可闪避", "击败敌人，召回其魂魄"]
    function detail(data, n) {
        if (!data.selectable)
            return "需要先解锁" + (n === 5 ? "毒素" : n === 4 ? "冲刺" : "爆炸");
        if (data.change)
            return data.change;
        if (data.effectKey === "explosion-unlock")
            return "2 倍攻击力  ·  冷却 5 秒";
        if (data.effectKey === "dash-unlock")
            return "前进 5 格  ·  2 倍攻击力";
        return data.description;
    }
    MouseArea {
        anchors.fill: parent
    }
    Item {
        anchors.centerIn: parent
        width: 1120
        height: 660
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 15
            text: deck.game.openingLeft > 0 ? "开局授印    /    " + (deck.game.options.draws - deck.game.openingLeft + 1) + "   ·   " + deck.game.options.draws : "第  " + gameController.playerLevel + "  级      /      " + (deck.relic ? "星罗秘藏" : deck.evolution ? "秘术进化" : "月下授印")
            color: "#edc784"
            font.letterSpacing: 3
            font.pixelSize: 17
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 54
            text: deck.relic ? "缔结月契" : deck.evolution ? (deck.needsBase ? "进化或补修" : "选择一项进化") : "选择一道秘术"
            color: "#fff0cb"
            font.pixelSize: 44
            font.bold: true
            font.family: "KaiTi"
            font.letterSpacing: 5
        }
        Text {
            y: 110
            anchors.horizontalCenter: parent.horizontalCenter
            text: deck.relic ? "本局永久生效    ·    不同月契可叠加" : deck.evolution ? (deck.needsBase ? "选择补修将保留进化机会，顺延到下一次普通选卡" : "选中的秘术会改变招式，效果持续至本局结束") : deck.game.lastPick ? "上次选择   ·   " + deck.game.lastPick : ""
            color: "#9ed2c8"
            font.pixelSize: 16
        }
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 155
            spacing: 30
            Repeater {
                model: deck.visible ? deck.game.cards : []
                delegate: Item {
                    id: card
                    required property var modelData
                    required property int index
                    readonly property int n: Math.max(0, deck.names.indexOf(modelData.accentKey))
                    readonly property color tone: deck.hues[n]
                    readonly property bool hot: mouse.containsMouse && modelData.selectable
                    width: 298
                    height: 393
                    property real enter: deck.game.options.steady ? 1 : 0
                    Component.onCompleted: if (!deck.game.options.steady)
                        appear.start()
                    SequentialAnimation {
                        id: appear
                        PauseAnimation {
                            duration: card.index * 54
                        }
                        NumberAnimation {
                            target: card
                            property: "enter"
                            to: 1
                            duration: 280
                            easing.type: Easing.OutCubic
                        }
                    }
                    opacity: enter * (modelData.selectable ? 1 : .52)
                    property real lift: hot ? -10 : 0
                    Behavior on lift {
                        NumberAnimation {
                            duration: 125
                            easing.type: Easing.OutCubic
                        }
                    }
                    y: (1 - enter) * 28 + lift
                    scale: 1 - (1 - enter) * .055
                    Rectangle {
                        anchors.fill: parent
                        color: "#061921"
                        border.color: card.hot ? "#fff0ce" : card.tone
                        border.width: card.hot ? 2 : 1
                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 7
                            color: "transparent"
                            border.color: card.tone
                            opacity: .42
                        }
                        Rectangle {
                            x: 8
                            y: 8
                            width: parent.width - 16
                            height: parent.height - 16
                            gradient: Gradient {
                                GradientStop {
                                    position: .46
                                    color: "#0008171d"
                                }
                                GradientStop {
                                    position: 1
                                    color: Qt.alpha(card.tone, card.hot ? .27 : .115)
                                }
                            }
                        }
                    }
                    Sigil {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 16
                        width: 180
                        relic: !!card.modelData.isRelic
                        number: card.modelData.isRelic ? card.modelData.art : card.n
                        scale: card.hot ? 1.05 : 1
                        Behavior on scale {
                            NumberAnimation {
                                duration: 160
                            }
                        }
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 206
                        text: card.modelData.tierLabel
                        font.pixelSize: 15
                        font.letterSpacing: 3
                        color: card.tone
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 235
                        text: card.modelData.title
                        font.pixelSize: 32
                        font.bold: true
                        font.family: "KaiTi"
                        color: "#fff1d2"
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 288
                        text: card.modelData.hint || deck.hints[card.n]
                        font.pixelSize: 17
                        color: "#d6e4df"
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 320
                        text: deck.detail(card.modelData, card.n)
                        font.pixelSize: 17
                        color: card.tone
                        width: 260
                        wrapMode: Text.Wrap
                        horizontalAlignment: Text.AlignHCenter
                    }
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 372
                        width: 42
                        height: 42
                        color: "#0b2128"
                        border.color: card.tone
                        rotation: 45
                        Text {
                            anchors.centerIn: parent
                            text: card.index + 1
                            color: "#fff2ce"
                            font.family: "Georgia"
                            font.pixelSize: 22
                            rotation: -45
                        }
                    }
                    MouseArea {
                        id: mouse
                        anchors.fill: parent
                        anchors.bottomMargin: -31
                        property int pressedId: -1
                        onPressed: pressedId = card.modelData.id
                        enabled: card.modelData.selectable
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: audio.cue("hover")
                        onClicked: deck.selectByMouse(card.index, pressedId)
                    }
                }
            }
        }
        Text {
            visible: !deck.evolution
            x: 200
            y: 616
            text: "按  1  /  2  /  3  或点击卡牌选择"
            color: "#c1d6d2"
            font.pixelSize: 17
        }
        Action {
            visible: !deck.evolution
            x: 642
            y: 605
            width: 270
            compact: true
            enabled: !!deck.game.stats.canRedraw
            opacity: enabled ? 1 : .5
            label: "重抽   [ R ]     剩余 " + (deck.game.stats.redraws || 0) + " 次"
            onClicked: {
                if (!pointerCooldown.running) {
                    pointerCooldown.start();
                    deck.game.refreshOffer();
                }
            }
        }
        Action {
            visible: deck.evolution
            anchors.horizontalCenter: parent.horizontalCenter
            y: 605
            compact: true
            label: "放弃进化，重抽 +1    [ 0 ]"
            onClicked: if (!pointerCooldown.running) {
                pointerCooldown.restart();
                deck.game.choose(-1);
            }
        }
    }
}
