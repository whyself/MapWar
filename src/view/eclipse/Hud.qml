import QtQuick

Item {
    id: hud
    required property var game
    readonly property var s: game.stats
    readonly property var b: game.boss
    readonly property var c: gameController
    readonly property color gold: "#f1cf90"
    readonly property color ivory: "#fff3d6"
    function cooldown(i) {
        return i === 1 ? s.retributionCooldownRemainingMs : i === 3 ? s.explosionCooldownRemainingMs : i === 4 ? s.dashCooldownRemainingMs : 0;
    }
    function total(i) {
        return i === 1 ? s.retributionCooldownMs : i === 3 ? s.explosionCooldownMs : i === 4 ? s.dashCooldownMs : 1;
    }
    function info(i) {
        if (i === 0)
            return Math.round(s.lifeStealPercent * 100) + "%";
        if (i === 1)
            return Math.round(s.thornsPercent * 100) + "%";
        if (i === 2)
            return s.talents?.[2]?.evolved ? "友军 × " + s.allies : s.poisonDamagePerSecond + " / 秒";
        if (i === 3)
            return s.advancedExplosion ? "E · 五点 5×" : "E  ·  " + s.explosionRange + " 格";
        return s.advancedDash ? "10 格 · 5×" : "空格 + 方向";
    }
    Column {
        anchors.right: parent.right
        anchors.rightMargin: 36
        y: 131
        visible: hud.s.chain >= 2
        Text {
            anchors.right: parent.right
            font.pixelSize: 39
            font.family: "KaiTi"
            font.bold: true
            style: Text.Outline
            styleColor: "#09141a"
            color: hud.gold
            text: (hud.s.chain || 0) + " 连斩"
            onTextChanged: if (visible && !hud.game.options.steady)
                pulse.restart()
            NumberAnimation on scale {
                id: pulse
                from: 1.25
                to: 1
                duration: 220
                easing.type: Easing.OutCubic
                running: false
            }
        }
        Text {
            anchors.right: parent.right
            text: "最高  " + (hud.s.bestChain || 0)
            color: hud.ivory
            font.pixelSize: 16
        }
    }
    component Bar: Rectangle {
        id: bar
        required property real ratio
        required property color tone
        color: "#392f32"
        height: 9
        Rectangle {
            height: parent.height
            color: "#efdbad"
            width: parent.width * Math.min(1, bar.ratio)
            Behavior on width {
                NumberAnimation {
                    duration: 370
                    easing.type: Easing.OutQuad
                }
            }
        }
        Rectangle {
            height: parent.height
            color: bar.tone
            width: parent.width * Math.min(1, bar.ratio)
        }
    }
    Rectangle {
        x: 23
        y: 22
        width: 331
        height: 91
        color: "#e405151e"
        border.color: "#a4937951"
        Rectangle {
            width: 51
            height: 51
            x: 21
            y: 20
            rotation: 45
            color: "#0e2c34"
            border.color: hud.gold
            Text {
                anchors.centerIn: parent
                rotation: -45
                color: hud.gold
                text: hud.c.playerLevel
                font.family: "Georgia"
                font.pixelSize: 27
            }
        }
        Text {
            x: 95
            y: 10
            color: hud.ivory
            text: "生命    " + hud.c.playerHp + " / " + hud.c.playerMaxHp
            font.pixelSize: 16
            font.bold: true
        }
        Bar {
            x: 95
            y: 36
            width: 215
            tone: "#eb543b"
            ratio: hud.c.playerHp / hud.c.playerMaxHp
        }
        Text {
            x: 95
            y: 48
            color: "#92d9ce"
            text: "经验    " + hud.c.playerExperience + " / " + hud.c.playerExperienceToNextLevel
            font.pixelSize: 14
        }
        Bar {
            x: 95
            y: 72
            height: 5
            width: 215
            tone: "#50c9bb"
            ratio: hud.c.playerExperienceToNextLevel ? hud.c.playerExperience / hud.c.playerExperienceToNextLevel : 1
        }
    }
    Rectangle {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 22
        width: 263
        height: 50
        color: "#e405151e"
        border.color: "#90937951"
        Text {
            anchors.centerIn: parent
            text: hud.game.clock(hud.c.elapsedMs) + "     /     " + (hud.b.id ? "首领降临" : hud.c.playerLevel < 50 ? "五十级 · 赤鬼" : "百级 · 夜叉王")
            color: hud.ivory
            font.pixelSize: 18
        }
    }
    Rectangle {
        anchors.right: parent.right
        anchors.rightMargin: 23
        y: 22
        width: 239
        height: 91
        color: "#e405151e"
        border.color: "#a4937951"
        Text {
            x: 19
            y: 10
            text: "得分"
            color: hud.gold
            font.pixelSize: 18
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 18
            y: 6
            text: hud.c.score
            color: hud.ivory
            font.family: "Georgia"
            font.pixelSize: 29
        }
        Text {
            x: 19
            y: 54
            text: (hud.s.revivals < 0 ? "练习 · 无限复生" : "复生  × " + (hud.s.revivals || 0)) + (hud.game.options.mute ? "    静音" : "")
            color: "#aacabf"
            font.pixelSize: 15
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 18
            y: 54
            text: "Esc 暂停"
            color: hud.gold
            font.pixelSize: 15
            MouseArea {
                anchors.fill: parent
                anchors.margins: -10
                cursorShape: Qt.PointingHandCursor
                onClicked: hud.game.paused = true
            }
        }
    }
    Rectangle {
        visible: !!hud.b.id
        anchors.horizontalCenter: parent.horizontalCenter
        y: 84
        width: 490
        height: 65
        color: "#ec160f18"
        border.color: "#a36854"
        Text {
            x: 16
            y: 9
            text: (hud.b.rage ? "狂怒  " : "") + (hud.b.name || "") + "    " + (hud.b.hp || 0) + " / " + (hud.b.maxHp || 0)
            color: hud.ivory
            font.pixelSize: 18
        }
        Text {
            anchors.right: parent.right
            anchors.rightMargin: 14
            y: 9
            color: "#ff8c63"
            font.pixelSize: 17
            text: hud.b.entryRemainingMs > 0 ? "坠落  " + (hud.b.entryRemainingMs / 1000).toFixed(1) : hud.b.areaWindupRemainingMs > 0 ? (hud.b.pattern || "闪避") + "！  " + (hud.b.areaWindupRemainingMs / 1000).toFixed(1) : "蓄力  " + ((hud.b.areaCooldownRemainingMs || 0) / 1000).toFixed(1) + " s"
        }
        Bar {
            x: 16
            y: 43
            width: 458
            tone: "#d6422d"
            ratio: hud.b.maxHp ? hud.b.hp / hud.b.maxHp : 0
        }
    }
    // Keep the middle of the play field clear, including during boss warnings.
    Rectangle {
        x: 23
        y: 121
        width: 331
        height: 47
        color: "#e405151e"
        border.color: ready ? hud.gold : "#80699395"
        readonly property bool ready: hud.s.energy >= hud.s.capacity
        Text {
            x: 12
            y: 7
            text: "Q    月落     " + (parent.ready ? "可释放" : (hud.s.energy || 0) + " / " + (hud.s.capacity || 100))
            color: parent.ready ? hud.gold : "#9ae5db"
            font.pixelSize: 16
            font.bold: parent.ready
        }
        Text {
            x: 200
            y: 8
            text: "环斩   " + (hud.s.combo || 0) + " / " + (hud.s.finishAt || 3) + (hud.s.ward ? "   护" : "")
            color: hud.s.ward ? hud.gold : hud.ivory
            font.pixelSize: 15
        }
        Bar {
            x: 12
            y: 34
            width: 307
            height: 5
            ratio: (hud.s.energy || 0) / (hud.s.capacity || 100)
            tone: parent.ready ? hud.gold : "#66dfd4"
        }
    }
    Rectangle {
        visible: hud.s.altarMs > 0
        x: 23
        y: (hud.s.relics?.length || 0) > 0 ? 231 : 177
        width: 274
        height: 67
        color: "#ed051a22"
        border.color: "#839a8b"
        Text {
            x: 12
            y: 6
            color: hud.gold
            text: "守住青色祭坛   ·   " + ((hud.s.altarMs || 0) / 1000).toFixed(1) + " 秒"
            font.pixelSize: 16
        }
        Text {
            x: 12
            y: 31
            text: "恢复 25% 生命，蓄满月能，重抽 +1"
            font.pixelSize: 14
            color: "#c8eee5"
        }
        Bar {
            x: 11
            y: 55
            height: 5
            width: 252
            ratio: hud.s.altarProgress || 0
            tone: "#67f4d3"
        }
    }
    Row {
        x: 23
        y: 176
        spacing: 5
        Repeater {
            model: hud.s.relics?.length || 0
            delegate: Rectangle {
                id: charm
                required property int index
                readonly property var dataItem: hud.s.relics?.[index] || {}
                width: 48
                height: 48
                color: "#061921"
                border.color: over.containsMouse ? hud.gold : "#918561"
                Sigil {
                    anchors.centerIn: parent
                    width: 44
                    number: charm.dataItem.art || 0
                    relic: true
                }
                MouseArea {
                    id: over
                    anchors.fill: parent
                    hoverEnabled: true
                }
                Rectangle {
                    visible: over.containsMouse
                    y: 53
                    width: 265
                    height: 88
                    color: "#f2061822"
                    border.color: hud.gold
                    Text {
                        x: 12
                        y: 8
                        color: hud.ivory
                        text: [charm.dataItem.name, charm.dataItem.hint, charm.dataItem.detail].join("\n")
                        lineHeight: 1.35
                        font.pixelSize: 15
                    }
                }
            }
        }
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        spacing: 7
        Repeater {
            model: 5
            delegate: Rectangle {
                id: skill
                required property int index
                readonly property var talent: hud.s.talents?.[index] || {}
                readonly property real remaining: hud.cooldown(index) || 0
                width: 169
                height: 68
                color: "#ed061921"
                border.color: talent.unlocked ? (talent.evolved ? "#ffd475" : "#829589") : "#516264"
                Sigil {
                    x: 7
                    y: 7
                    width: 53
                    number: skill.index === 2 && skill.talent.evolved ? 5 : skill.index
                    opacity: skill.talent.unlocked ? (skill.remaining ? .38 : 1) : .22
                }
                Text {
                    x: 65
                    y: 10
                    text: skill.talent.name || ""
                    color: skill.talent.unlocked ? hud.ivory : "#9bb6b7"
                    font.pixelSize: text.length > 4 ? 14 : 17
                    font.bold: true
                }
                Text {
                    x: 65
                    y: 36
                    text: !skill.talent.unlocked ? "未解锁" : skill.remaining > 0 ? (skill.remaining / 1000).toFixed(1) + " 秒" : hud.info(skill.index)
                    color: skill.talent.unlocked ? "#80e9ce" : "#809596"
                    font.pixelSize: 14
                }
                Text {
                    anchors.right: parent.right
                    anchors.rightMargin: 6
                    y: 4
                    text: skill.talent.evolved ? "◆" : skill.talent.rank > 1 ? skill.talent.rank : ""
                    color: hud.gold
                    font.pixelSize: 13
                }
                Bar {
                    y: 64
                    x: 2
                    width: 165
                    height: 3
                    tone: hud.gold
                    visible: !!skill.talent.unlocked && [1, 3, 4].includes(skill.index)
                    ratio: 1 - skill.remaining / (hud.total(skill.index) || 1)
                }
            }
        }
    }
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 113
        visible: hud.game.notice !== "" || (hud.c.elapsedMs < 12500 && !hud.b.id)
        text: hud.game.notice || (hud.c.elapsedMs < 5200 ? "方向键移动攻击    ·    按住 J 原地连斩" : "月能满后按 Q 释放月落    ·    靠近月魄回血")
        font.pixelSize: 18
        color: hud.ivory
        style: Text.Outline
        styleColor: "#09212a"
    }
}
