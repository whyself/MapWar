import QtQuick
import "../eclipse" as E

Item {
    id: root
    required property var game
    property var h: game.h
    signal pause
    signal cast(int i)
    component Label: Text {
        color: "#e8efe4"
        font.family: "Microsoft YaHei"
        font.pixelSize: 17
    }
    component Gauge: Rectangle {
        required property real value
        required property color tint
        color: "#203640"
        height: 8
        Rectangle {
            color: parent.tint
            height: parent.height
            width: parent.width * Math.max(0, Math.min(1, parent.value))
        }
    }
    Rectangle {
        x: 38
        y: 88
        width: 1204
        height: 544
        color: "transparent"
        border.color: root.h.risk ? "#ff6943" : "#957d54"
        border.width: 2
    }
    Label {
        x: 40
        y: 14
        font.family: "KaiTi"
        font.bold: true
        font.pixelSize: 26
        color: "#ffda95"
        text: root.game.styles[root.h.path] + " · " + root.h.rank + "阶"
    }
    Label {
        x: 199
        y: 18
        width: 161
        font.pixelSize: 16
        horizontalAlignment: Text.AlignRight
        text: (root.h.shields ? "盾 ×" + root.h.shields + "     " : "") + root.h.hp + " / " + root.h.maxHp
    }
    Gauge {
        x: 40
        y: 50
        width: 320
        height: 12
        value: root.h.hp / root.h.maxHp
        tint: root.h.hp < root.h.maxHp * .3 ? "#ff5d36" : "#e54936"
    }
    Gauge {
        x: 40
        y: 68
        width: 320
        height: 4
        value: root.h.xp / root.h.need
        tint: "#ffc65a"
    }
    Label {
        x: 395
        width: 490
        horizontalAlignment: Text.AlignHCenter
        y: 10
        font.pixelSize: 23
        font.bold: true
        text: (root.h.risk ? "险契  ·  " : "") + root.h.room + " / 9    " + root.h.title + "    " + root.h.task + (root.h.boss ? "" : "   " + root.h.done + " / " + root.h.goal)
        color: root.h.risk ? "#ffa26a" : "#ffebc3"
    }
    Item {
        x: 426
        y: 49
        visible: root.h.boss
        Gauge {
            width: 334
            height: 10
            value: root.h.life
            tint: "#ed6652"
        }
        Gauge {
            width: 334
            y: 15
            height: 6
            value: root.h.broken ? 1 : root.h.stagger
            tint: root.h.broken ? "#58ffde" : "#ffca67"
        }
        Label {
            x: 350
            y: -4
            font.pixelSize: 16
            color: root.h.broken ? "#78ffe5" : "#eccb8a"
            text: root.h.broken ? "破势 " + root.h.broken.toFixed(1) : Math.ceil(root.h.life * 100) + "%"
        }
    }
    Row {
        visible: !root.h.boss
        anchors.horizontalCenter: parent.horizontalCenter
        y: 57
        spacing: 24
        Repeater {
            model: 9
            Rectangle {
                required property int index
                width: 11
                height: 11
                rotation: 45
                color: index < root.h.room ? "#fcbb5f" : "#182f35"
                border.color: (index + 1) % 3 ? "#b79865" : "#f16243"
                border.width: 2
            }
        }
    }
    Label {
        x: 938
        y: 14
        text: root.game.timeText(root.h.time) + "    " + root.h.kills + " 斩"
        font.pixelSize: 20
    }
    Label {
        x: 938
        y: 49
        color: "#b1c9c5"
        text: root.game.modes[root.h.mode] + "    " + root.h.score + " 分"
    }
    E.Action {
        x: 1120
        y: 23
        width: 120
        compact: true
        label: "暂停  Esc"
        onClicked: root.pause()
    }
    Label {
        x: 45
        y: 646
        text: root.h.combo > 2 ? root.h.combo + " 连斩" : "自动出招"
        font.family: "KaiTi"
        font.pixelSize: 28
        font.bold: true
        color: "#ffce77"
    }
    Gauge {
        x: 46
        y: 679
        width: 164
        height: 2
        visible: root.h.combo > 2
        value: root.h.chainFill
        tint: "#ffb656"
    }
    Label {
        x: 46
        y: 684
        text: "伤害 " + root.h.power + "    攻速 " + root.h.speed + "%"
        font.pixelSize: 15
        color: "#afcecb"
    }
    Row {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 645
        spacing: 19
        Repeater {
            model: 3
            delegate: Rectangle {
                id: skill
                required property int index
                readonly property real fill: index === 0 ? (root.h.dashes + (root.h.dashes < root.h.dashMax ? root.h.dashFill : 0)) / root.h.dashMax : index === 1 ? 1 - root.h.cd / root.h.period : root.h.energy * .01
                readonly property bool ready: index === 0 ? root.h.dashes > 0 : index === 1 ? root.h.cd <= 0 : root.h.energy >= 100
                width: 205
                height: 60
                color: ready ? index === 2 ? "#733625" : "#13363b" : "#102129"
                border.color: ready ? index === 2 ? "#ffce69" : "#679898" : "#3a5053"
                E.Sigil {
                    x: 6
                    y: 6
                    width: 48
                    number: [1, 3, 5][skill.index]
                    opacity: skill.ready ? 1 : .45
                }
                Label {
                    x: 61
                    y: 7
                    font.bold: true
                    font.pixelSize: 16
                    text: ["空格   冲刺", "E    聚爆", "Q    月蚀"][skill.index]
                    color: skill.ready ? "#fff1c7" : "#a3b6b2"
                }
                Label {
                    x: 61
                    y: 31
                    font.pixelSize: 14
                    color: "#bddad4"
                    text: skill.index === 0 ? root.h.dashes + " / " + root.h.dashMax + " 次" : skill.index === 1 ? (skill.ready ? "就绪" : root.h.cd.toFixed(1) + " 秒") : root.h.ult ? "爆发 " + root.h.ult.toFixed(1) + " 秒" : skill.ready ? "满月 · 就绪" : Math.floor(root.h.energy) + "%"
                }
                Gauge {
                    x: 1
                    y: 56
                    width: 203
                    height: 3
                    value: skill.fill
                    tint: skill.index === 2 ? "#ffc65b" : "#76e4da"
                }
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onPressed: root.cast(skill.index)
                }
            }
        }
    }
    Label {
        x: 1006
        width: 234
        y: 649
        horizontalAlignment: Text.AlignRight
        font.pixelSize: 16
        text: root.h.boss ? "冲刺、聚爆削减架势" : root.h.seal ? "停留在青圈内点亮阵眼" : root.h.room === 1 ? "WASD 或方向键移动" : root.h.room === 5 ? "引入怪群，聚爆清场" : "优先击杀金环镇守"
    }
    Label {
        x: 1006
        width: 234
        y: 681
        horizontalAlignment: Text.AlignRight
        color: "#c9ae81"
        font.pixelSize: 15
        text: root.h.boss ? "破势时开启月蚀" : "红区填满前冲刺闪避"
    }
}
