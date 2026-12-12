import QtQuick

Rectangle {
    id: sheet
    required property var game
    readonly property bool won: game.phase === "win"
    readonly property bool dead: game.phase === "death"
    readonly property bool lost: dead && game.stats.revivals === 0
    readonly property bool practice: game.stats.revivals < 0
    color: "#ce020e17"
    Image {
        anchors.fill: parent
        source: "../assets/eclipse/moon.png"
        fillMode: Image.PreserveAspectCrop
        visible: sheet.won
        opacity: .78
    }
    MouseArea {
        anchors.fill: parent
    }
    Rectangle {
        anchors.centerIn: parent
        anchors.horizontalCenterOffset: sheet.won ? -parent.width * .16 : 0
        width: 720
        height: 596
        onVisibleChanged: if (visible && !sheet.game.options.steady)
            arrive.restart()
        NumberAnimation on scale {
            id: arrive
            running: false
            from: .94
            to: 1
            duration: 240
            easing.type: Easing.OutCubic
        }
        color: "#f8071e28"
        border.color: "#bf9c62"
        Rectangle {
            anchors.fill: parent
            anchors.margins: 8
            color: "transparent"
            border.color: "#508a987f"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 32
            text: sheet.won ? "天 光 破 晓" : sheet.lost ? "夜 行 终 了" : sheet.dead ? "魂 归 月 下" : "夜 行 暂 歇"
            font.family: "KaiTi"
            font.pixelSize: 42
            font.bold: true
            color: sheet.dead ? "#ff9474" : "#ffdfa1"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 100
            text: "等级  " + gameController.playerLevel + "       得分  " + gameController.score + "       用时  " + sheet.game.clock(gameController.elapsedMs) + "       倒下  " + gameController.playerDeathCount
            color: "#e3eded"
            font.pixelSize: 18
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 135
            text: "斩妖  " + (sheet.game.stats.kills || 0) + "       最高连斩  " + (sheet.game.stats.bestChain || 0) + "       祭坛  " + (sheet.game.stats.altars || 0) + "       完美闪避  " + (sheet.game.stats.perfect || 0) + "      ·      种子  " + sheet.game.seed
            color: "#8fe2cf"
            font.pixelSize: 16
        }
        Rectangle {
            x: 42
            y: 172
            width: 636
            height: 1
            color: "#718c8976"
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 191
            color: "#ebd4a6"
            font.pixelSize: 17
            lineHeight: 1.45
            horizontalAlignment: Text.AlignHCenter
            text: sheet.won ? (sheet.practice ? "练习通关，本局不计入战绩。" : "夜叉王已败，石庭重见天日。") + "\n" + gameController.victoryCompletedAt + "    ·    经验 ×" + gameController.experienceMultiplier.toFixed(1) : sheet.lost ? "本局复生机会已用尽。\n再来一局可探索新地图，按 T 可重试原来的开局。" : sheet.dead ? "保留本局成长，满血复生并获得 2 秒保护。\n" + (sheet.practice ? "练习模式 · 无限复生" : "本局还剩一次复生机会") : "方向键移动攻击    ·    J 连斩    ·    Q 月落    ·    空格 + 方向键冲刺    ·    E 爆炸\n" + (sheet.practice ? "练习模式 · 无限复生" : "剩余复生  × " + sheet.game.stats.revivals) + "       /       M   " + (sheet.game.options.mute ? "恢复声音" : "静音") + "       /       F11   全屏"
        }
        Column {
            x: 50
            y: 265
            spacing: 3
            Repeater {
                model: sheet.visible ? (sheet.game.stats.relics || []) : []
                Item {
                    required property var modelData
                    width: 618
                    height: 33
                    Sigil {
                        width: 32
                        number: parent.modelData.art
                        relic: true
                    }
                    Text {
                        x: 44
                        y: 5
                        font.pixelSize: 16
                        color: "#ffe2a5"
                        text: parent.modelData.name
                    }
                    Text {
                        x: 153
                        y: 6
                        font.pixelSize: 15
                        color: "#cde4dd"
                        text: parent.modelData.hint + "   ·   " + parent.modelData.detail
                    }
                }
            }
        }
        Text {
            visible: !sheet.game.stats.relics?.length
            anchors.horizontalCenter: parent.horizontalCenter
            y: 317
            color: "#97b2ae"
            font.pixelSize: 17
            lineHeight: 1.55
            horizontalAlignment: Text.AlignHCenter
            text: "15 级开启月契，此后每 20 级可再缔结一项。\n普通攻击命中可积攒月能，第三击触发环斩。"
        }
        Action {
            x: 45
            y: 470
            width: 306
            primary: true
            label: sheet.won || sheet.lost ? "再来一局" : sheet.dead ? "原地复生" : "继续夜行"
            onClicked: sheet.game.confirm()
        }
        Action {
            x: 368
            y: 470
            width: 306
            label: "返回主菜单"
            onClicked: sheet.game.home()
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 545
            color: "#acc5be"
            font.pixelSize: 15
            text: "Enter   确认            H   返回主菜单            T   同种子重开"
        }
    }
}
