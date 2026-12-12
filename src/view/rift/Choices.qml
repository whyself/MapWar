import QtQuick
import "../eclipse" as E

Item {
    id: root
    required property var game
    signal redraw
    readonly property var h: game.h
    readonly property bool start: game.page === "paths"
    readonly property bool challenge: !start && h.room < 8 && h.left === 1
    readonly property var suits: ["#ffad62", "#79ebff", "#d4a7ff"]
    readonly property var descriptions: ["近身横扫，第三击环斩", "三发齐射，可穿透敌人", "三焰护身，周期震荡"]
    component Label: Text {
        font.family: "Microsoft YaHei"
        font.pixelSize: 17
        color: "#d9eeea"
        horizontalAlignment: Text.AlignHCenter
    }
    Label {
        y: 24
        width: parent.width
        text: root.start ? "序  章    /    选  择  流  派" : "第 " + root.h.room + " 关    ·    " + root.h.title + " 已破    /    " + (root.h.left === 2 ? "契约达成  ·  可选两次" : "选择一项带入下一关")
        color: "#deb976"
        font.pixelSize: 16
    }
    Label {
        y: 52
        width: parent.width
        text: root.start ? "今夜，以何道入阵？" : root.h.awaken ? "月  相  觉  醒" : "择  取  灵  印"
        font.family: "KaiTi"
        font.pixelSize: 40
        font.bold: true
        color: "#fff0cd"
    }
    E.Action {
        visible: root.start
        label: "Esc   返回"
        x: 48
        y: 43
        width: 146
        compact: true
        onClicked: root.game.back()
    }
    E.Action {
        visible: !root.start && !root.h.awaken
        enabled: root.h.redraws > 0
        opacity: enabled ? 1 : .5
        x: 1056
        y: 47
        width: 165
        compact: true
        label: "R    重抽 × " + root.h.redraws
        onClicked: root.redraw()
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: root.start ? 130 : 157
        spacing: 26
        Repeater {
            model: root.visible ? (root.start ? 3 : root.h.offers.length) : 0
            delegate: Item {
                id: card
                required property int index
                readonly property bool lit: root.game.choice === index
                readonly property var offer: root.h.offers[index] || ({
                        title: "",
                        body: "",
                        art: 0,
                        stack: 0
                    })
                readonly property string tone: root.start ? root.suits[index] : (root.h.awaken ? "#ffd279" : "#90e5d4")
                width: root.start ? 314 : 330
                height: root.start ? 414 : 346
                y: lit ? -7 : 3
                scale: mouse.pressed ? .97 : lit ? 1.025 : 1
                Behavior on y {
                    NumberAnimation {
                        duration: 160
                        easing.type: Easing.OutCubic
                    }
                }
                Behavior on scale {
                    NumberAnimation {
                        duration: 125
                    }
                }
                Rectangle {
                    anchors.fill: parent
                    color: "#011620"
                    border.color: "#426565"
                }
                Item {
                    anchors.fill: parent
                    clip: true
                    visible: root.start
                    Image {
                        source: "../assets/eclipse/paths.png"
                        width: parent.width * 3
                        height: width * 2 / 3
                        x: -card.index * parent.width
                        y: -89
                        mipmap: true
                    }
                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop {
                                position: 0
                                color: "#3b031219"
                            }
                            GradientStop {
                                position: .44
                                color: "#00061c22"
                            }
                            GradientStop {
                                position: .82
                                color: "#ed081a22"
                            }
                            GradientStop {
                                position: 1
                                color: "#081a22"
                            }
                        }
                    }
                }
                Item {
                    anchors.fill: parent
                    visible: !root.start
                    E.Sigil {
                        number: card.offer.art
                        relic: true
                        width: 150
                        anchors.horizontalCenter: parent.horizontalCenter
                        y: 27
                    }
                    Label {
                        y: 181
                        width: parent.width
                        text: card.offer.stack ? "叠加至 " + (card.offer.stack + 1) + " 层" : root.h.awaken ? "觉 醒" : "灵 印"
                        font.pixelSize: 14
                        color: card.tone
                    }
                }
                Rectangle {
                    x: 13
                    y: 13
                    width: 37
                    height: 37
                    color: "#d0041820"
                    border.color: card.tone
                    Label {
                        anchors.centerIn: parent
                        text: card.index + 1
                        font.family: "Georgia"
                        font.pixelSize: 23
                        color: card.tone
                    }
                }
                Label {
                    width: parent.width
                    y: root.start ? 294 : 210
                    font.family: "KaiTi"
                    font.pixelSize: 36
                    font.bold: true
                    font.letterSpacing: 4
                    color: card.tone
                    text: root.start ? root.game.styles[card.index] : card.offer.title
                }
                Label {
                    width: parent.width - 64
                    x: 32
                    y: root.start ? 352 : 263
                    wrapMode: Text.WrapAnywhere
                    lineHeight: 1.28
                    text: root.start ? root.descriptions[card.index] : card.offer.body
                }
                Rectangle {
                    anchors.fill: parent
                    color: card.lit ? "transparent" : "#24041620"
                    border.color: card.lit ? card.tone : "#898065"
                    border.width: card.lit ? 2 : 1
                }
                Rectangle {
                    width: 13
                    height: 13
                    rotation: 45
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height - 7
                    color: card.tone
                    visible: card.lit
                }
                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onPositionChanged: if (root.game.choice !== card.index) {
                        root.game.choice = card.index;
                        audio.cue("hover");
                    }
                    onClicked: root.game.choose(card.index)
                }
            }
        }
    }
    Row {
        visible: root.start
        y: 569
        anchors.horizontalCenter: parent.horizontalCenter
        spacing: 10
        Repeater {
            model: root.game.modes
            E.Action {
                required property int index
                required property string modelData
                width: 157
                compact: true
                primary: root.game.options.difficulty === index
                label: modelData
                onClicked: root.game.options.difficulty = index
            }
        }
    }
    Label {
        visible: root.start
        width: parent.width
        y: 623
        color: "#ffda91"
        text: ["听风    135 点生命，敌人更脆弱，适合熟悉招式", "破阵    标准难度，九关连战，每三关迎战首领", "修罗    高压挑战，敌人更强，咒阵更密集"][root.game.options.difficulty]
    }
    E.Action {
        visible: root.challenge
        anchors.horizontalCenter: parent.horizontalCenter
        y: 534
        width: 480
        primary: root.game.wager
        compact: true
        label: root.game.wager ? "F    已立险契  ·  再按取消" : "F    立险契  ·  加压换双份强化"
        onClicked: root.game.wager = !root.game.wager
    }
    Label {
        y: root.challenge ? 595 : 550
        width: parent.width
        visible: !root.start
        color: root.game.wager ? "#ff9d79" : "#ffdf9e"
        text: root.h.left > 1 ? "完成本次选择后，还可再选一枚灵印" : root.game.wager ? "放弃回血，下一关敌人生命与伤害 +22%，增援加快并追加咒阵" : "过关回复 " + (root.h.boss ? 25 : 10) + " 点生命    ·    当前 " + root.h.hp + " / " + root.h.maxHp + "    ·    " + root.h.rank + " 阶   " + root.game.styles[root.h.path]
    }
    Label {
        visible: !root.start
        y: 631
        width: parent.width
        color: "#90bcb8"
        font.pixelSize: 15
        text: root.h.build
    }
    Label {
        width: parent.width
        y: 670
        color: "#adc2bd"
        text: root.start ? "↑ ↓  难度     ·     1 / 2 / 3  选定并出发     ·     WASD  移动     空格  冲刺     E  聚爆     Q  月蚀" : "1 / 2 / 3   选择强化       或       ← →  选择    Enter  确认"
    }
}
