import QtQuick
import QtQuick.Controls as C

Item {
    id: menu
    required property var game
    property int page: 0
    property int cursor: 0
    property bool keyboard: true
    HoverHandler {
        enabled: menu.visible && menu.page === 0
        onPointChanged: if (point.position.x > 0 && point.position.y > 0 && !hoverLock.running)
            menu.keyboard = false
    }
    Timer {
        id: hoverLock
        interval: 160
    }
    readonly property var entries: ["开始夜行", "行程设置", "声音与画面", "通关战绩", "操作指南", "退出游戏"]
    readonly property var prefs: game.options
    readonly property real inset: Math.max(68, width * .073)
    property real breeze: 0
    function activate(i) {
        if (i === 0)
            game.begin();
        else if (i === 5)
            Qt.quit();
        else
            page = i;
    }
    function handle(k) {
        keyboard = true;
        hoverLock.restart();
        if (k === Qt.Key_Escape) {
            page = 0;
            return;
        }
        if (page)
            return;
        if (k === Qt.Key_Up || k === Qt.Key_W || k === Qt.Key_Down || k === Qt.Key_S) {
            cursor = (cursor + ((k === Qt.Key_W || k === Qt.Key_Up) ? 5 : 1)) % 6;
            audio.cue("hover");
        }
        if (k === Qt.Key_Return || k === Qt.Key_Enter || k === Qt.Key_Space)
            activate(cursor);
    }
    Image {
        anchors.fill: parent
        source: "../assets/eclipse/moon.png"
        fillMode: Image.PreserveAspectCrop
        horizontalAlignment: Image.AlignHCenter
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0
                color: menu.page ? "#f2031822" : "#3a031922"
            }
            GradientStop {
                position: .43
                color: menu.page ? "#ec031822" : "#00031822"
            }
            GradientStop {
                position: .66
                color: "#00031822"
            }
        }
    }
    NumberAnimation on breeze {
        from: 0
        to: 1
        duration: 19000
        loops: Animation.Infinite
        running: menu.visible && !menu.prefs.steady
    }
    Repeater {
        model: menu.visible ? 45 : 0
        delegate: Item {
            required property int index
            readonly property real f: (index * .618 + menu.breeze * (index % 3 + 1)) % 1
            x: menu.width * ((index * .389 + .7 - f * .31 + 1) % 1) + Math.sin(f * 16) * 28
            y: menu.height * f
            rotation: f * 550 + index * 21
            opacity: Math.sin(f * Math.PI) * .75
            width: index % 4 === 0 ? 16 : 4
            height: width * .50
            Rectangle {
                anchors.fill: parent
                radius: height * .45
                color: parent.index % 4 === 0 ? "#ff542a" : "#ffcb75"
            }
            Rectangle {
                anchors.centerIn: parent
                visible: parent.index % 4 === 0
                width: parent.width * .44
                height: parent.height * 1.7
                radius: 3
                color: "#de3d27"
                rotation: 23
            }
        }
    }
    Item {
        visible: menu.page === 0
        x: menu.inset
        y: parent.height / 2 - 320
        width: 480
        height: 640
        Image {
            x: -29
            y: 20
            width: 477
            height: 159
            mipmap: true
            source: "../assets/eclipse/title.png"
        }
        Rectangle {
            x: 449
            y: 108
            width: 29
            height: 50
            color: "#bc3222"
            rotation: 5
            radius: 2
            Text {
                anchors.centerIn: parent
                text: "夜\n行"
                font.family: "KaiTi"
                font.pixelSize: 20
                color: "#fff0cd"
            }
        }
        Row {
            x: 15
            y: 193
            spacing: 16
            Rectangle {
                width: 42
                height: 1
                y: 9
                color: "#cda96c"
            }
            Text {
                text: "MAPWAR   /   LUNAR ECLIPSE"
                font.family: "Georgia"
                font.letterSpacing: 4
                font.pixelSize: 14
                color: "#e7c28a"
            }
            Rectangle {
                width: 42
                height: 1
                y: 9
                color: "#cda96c"
            }
        }
        Column {
            x: 4
            y: 254
            spacing: 3
            Repeater {
                model: menu.entries
                delegate: Item {
                    id: entry
                    required property int index
                    required property string modelData
                    readonly property bool chosen: menu.cursor === index
                    width: 345
                    height: 52
                    x: chosen ? 6 : 0
                    Behavior on x {
                        NumberAnimation {
                            duration: 170
                            easing.type: Easing.OutCubic
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        opacity: entry.chosen ? 1 : 0
                        Behavior on opacity {
                            NumberAnimation {
                                duration: 140
                            }
                        }
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop {
                                position: 0
                                color: "#9e2e20"
                            }
                            GradientStop {
                                position: .4
                                color: "#cc3822"
                            }
                            GradientStop {
                                position: 1
                                color: "#00ba3221"
                            }
                        }
                        Rectangle {
                            width: 212
                            height: 1
                            color: "#de9259"
                        }
                        Rectangle {
                            width: 212
                            height: 1
                            y: 51
                            color: "#de9259"
                        }
                    }
                    Rectangle {
                        x: 20
                        anchors.verticalCenter: parent.verticalCenter
                        width: entry.chosen ? 12 : 7
                        height: width
                        rotation: 45
                        color: "transparent"
                        border.color: entry.chosen ? "#fff4cf" : "#ac9060"
                        Rectangle {
                            visible: entry.chosen
                            anchors.centerIn: parent
                            width: 6
                            height: 6
                            color: "#ffedb9"
                        }
                    }
                    Text {
                        x: 58
                        anchors.verticalCenter: parent.verticalCenter
                        text: entry.modelData
                        color: entry.chosen ? "#fff5cf" : "#deece9"
                        font.pixelSize: entry.chosen ? 28 : 24
                        font.family: "KaiTi"
                        font.bold: true
                        font.letterSpacing: 5
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onPositionChanged: if (!menu.keyboard && menu.cursor !== entry.index) {
                            menu.cursor = entry.index;
                            audio.cue("hover");
                        }
                        onClicked: {
                            menu.cursor = entry.index;
                            audio.cue("choose");
                            menu.activate(entry.index);
                        }
                    }
                }
            }
        }
        Text {
            x: 16
            y: 616
            text: "↑ ↓   选择       Enter   确认       F11   全屏"
            color: "#9eb8ba"
            font.pixelSize: 15
            font.family: "Microsoft YaHei"
        }
    }
    component Setting: Item {
        id: row
        required property string title
        required property real current
        required property real lo
        required property real hi
        required property real step
        property string unit: "×"
        signal change(real n)
        width: 448
        height: 83
        Text {
            text: row.title
            font.pixelSize: 19
            color: "#f3ebd4"
        }
        Text {
            anchors.right: parent.right
            text: row.current.toFixed(row.step === 1 ? 0 : 1) + row.unit
            color: "#ffce85"
            font.pixelSize: 21
        }
        C.Slider {
            id: control
            y: 32
            width: parent.width
            height: 40
            focusPolicy: Qt.NoFocus
            from: row.lo
            to: row.hi
            stepSize: row.step
            value: row.current
            snapMode: C.Slider.SnapAlways
            onMoved: row.change(value)
            background: Rectangle {
                x: control.leftPadding
                y: control.height / 2 - 2
                width: control.availableWidth
                height: 4
                color: "#465e62"
                Rectangle {
                    width: control.visualPosition * parent.width
                    height: 4
                    color: "#e8b977"
                }
            }
            handle: Rectangle {
                width: 15
                height: 15
                rotation: 45
                x: control.leftPadding + control.visualPosition * (control.availableWidth - width)
                y: (control.height - height) / 2
                color: control.pressed ? "#ff6c39" : "#f7da9c"
                border.color: "#fff2cc"
            }
        }
    }
    Item {
        visible: menu.page > 0
        x: menu.inset
        y: parent.height / 2 - 272
        width: 460
        height: 570
        Text {
            text: menu.entries[menu.page]
            font.family: "KaiTi"
            font.bold: true
            font.pixelSize: 46
            color: "#fff1d3"
        }
        Rectangle {
            y: 78
            width: 450
            height: 1
            color: "#9d8459"
        }
        Column {
            y: 112
            visible: menu.page === 1
            spacing: 2
            Setting {
                title: "经验倍率"
                current: menu.prefs.xp
                lo: .1
                hi: 10
                step: .1
                onChange: n => menu.prefs.xp = n
            }
            Setting {
                title: "玩家伤害倍率"
                current: menu.prefs.power
                lo: .1
                hi: 5
                step: .1
                onChange: n => menu.prefs.power = n
            }
            Setting {
                title: "开局选卡"
                current: menu.prefs.draws
                lo: 0
                hi: 10
                step: 1
                unit: " 次"
                onChange: n => menu.prefs.draws = n
            }
            Row {
                spacing: 10
                Repeater {
                    model: ["踏青", "夜行", "苦修"]
                    Action {
                        required property string modelData
                        required property int index
                        compact: true
                        width: 142
                        label: modelData
                        chosen: Math.abs(menu.prefs.xp - [7, 4, 1][index]) < .01 && Math.abs(menu.prefs.power - [2.5, 1.6, 1][index]) < .01 && menu.prefs.draws === [3, 2, 1][index]
                        onClicked: {
                            menu.prefs.xp = [7, 4, 1][index];
                            menu.prefs.power = [2.5, 1.6, 1][index];
                            menu.prefs.draws = [3, 2, 1][index];
                        }
                    }
                }
            }
        }
        Action {
            visible: menu.page === 1
            y: 433
            width: 448
            compact: true
            label: menu.prefs.practice ? "练习模式    ·    无限复生，战绩不入榜" : "夜行模式    ·    仅可复生一次"
            onClicked: menu.prefs.practice = !menu.prefs.practice
        }
        Column {
            y: 112
            visible: menu.page === 2
            spacing: 7
            Setting {
                title: "配乐"
                current: menu.prefs.music * 100
                lo: 0
                hi: 100
                step: 1
                unit: "%"
                onChange: n => menu.prefs.music = n / 100
            }
            Setting {
                title: "音效"
                current: menu.prefs.sfx * 100
                lo: 0
                hi: 100
                step: 1
                unit: "%"
                onChange: n => menu.prefs.sfx = n / 100
            }
            Action {
                width: 448
                compact: true
                label: "全部静音     ·     " + (menu.prefs.mute ? "开" : "关") + "       [ M ]"
                onClicked: menu.prefs.mute = !menu.prefs.mute
            }
            Action {
                width: 448
                compact: true
                label: "减少动态效果     ·     " + (menu.prefs.steady ? "开" : "关")
                onClicked: menu.prefs.steady = !menu.prefs.steady
            }
            Action {
                width: 448
                compact: true
                label: "战场画质    ·    " + (menu.prefs.nativeQuality ? "原生分辨率" : "流畅优先")
                onClicked: menu.prefs.nativeQuality = !menu.prefs.nativeQuality
            }
            Action {
                width: 448
                compact: true
                label: "切换全屏       [ F11 ]"
                onClicked: menu.game.key(Qt.Key_F11)
            }
        }
        Column {
            y: 116
            visible: menu.page === 3
            spacing: 22
            Text {
                text: "最高得分    /    TOP  3"
                font.pixelSize: 18
                color: "#f6c37d"
            }
            Text {
                visible: !menu.game.history.length
                text: "尚无战绩。击败百级夜叉王，留下第一笔记录。"
                font.pixelSize: 17
                color: "#dfebe6"
            }
            Repeater {
                model: menu.game.history
                Column {
                    required property int index
                    required property var modelData
                    spacing: 8
                    Text {
                        text: "0" + (parent.index + 1) + "     " + parent.modelData.score + "   分"
                        color: "#fff1d3"
                        font.pixelSize: 25
                    }
                    Text {
                        text: parent.modelData.completedAt + "     " + menu.game.clock(parent.modelData.clearTimeMs) + "     经验 ×" + Number(parent.modelData.experienceMultiplier).toFixed(1)
                        color: "#b4ccca"
                        font.pixelSize: 16
                    }
                }
            }
        }
        Column {
            y: 111
            visible: menu.page === 4
            spacing: 14
            Repeater {
                model: ["方向键 / WASD   移动或攻击    ·    J   原地连斩", "空格 + 方向键   冲刺闪避    ·    E   延时爆炸", "Q   月落，清除小怪预警并短暂无敌", "1 / 2 / 3   选卡    ·    R   重抽    ·    0   放弃进化", "Esc   暂停    ·    M   静音    ·    F11   全屏"]
                Text {
                    required property string modelData
                    text: modelData
                    font.pixelSize: 18
                    color: "#e1eddf"
                }
            }
            Text {
                width: 458
                wrapMode: Text.Wrap
                text: "每 5 级选卡，10、30、60 级可进化。15 级起每 20 级缔结月契。守祭坛 2.4 秒可回血和重抽。命中前 0.28 秒冲刺可完美闪避。击败百级夜叉王通关。"
                font.pixelSize: 18
                lineHeight: 1.5
                color: "#ffce8a"
            }
        }
        Action {
            y: 505
            label: "返回       Esc"
            width: 211
            compact: true
            onClicked: menu.page = 0
        }
    }
    Text {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 26
        style: Text.Outline
        styleColor: "#8013262c"
        color: "#ffebc0"
        font.pixelSize: 14
        text: menu.prefs.mute ? "M   恢复声音" : "M   静音"
    }
}
