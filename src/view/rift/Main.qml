import QtQuick
import QtCore
import MapWar.Rift 1.0
import "../eclipse" as E

Window {
    id: app
    title: "月蚀行者  ·  裂境    /    MapWar III"
    width: Math.min(1280, Screen.desktopAvailableWidth * .94)
    height: Math.min(width * 9 / 16, Screen.desktopAvailableHeight * .91)
    minimumWidth: 800
    minimumHeight: 450
    visible: true
    color: "#061720"
    property string page: "menu"
    property bool scripted: false
    property var held: ({})
    property var h: arena.hud
    readonly property alias options: prefs
    readonly property real ui: Math.min(width / 1280, height / 720)
    readonly property var styles: ["绯刃", "流星", "狐焰"]
    readonly property var modes: ["听风", "破阵", "修罗"]
    readonly property bool live: page === "fight"
    readonly property bool inRun: ["fight", "pause", "reward", "end"].includes(page)
    property int choice: 0
    property bool wager: false
    property bool fromPause: false
    Settings {
        id: prefs
        category: "Rift"
        property real music: .45
        property real sfx: .68
        property bool mute: false
        property bool steady: false
        property int difficulty: 1
        property string records: "[]"
        onMusicChanged: app.mix()
        onSfxChanged: app.mix()
        onMuteChanged: app.mix()
    }
    Timer {
        id: lock
        interval: 260
    }
    function mix() {
        audio.mix(inRun ? (h.boss ? 2 : 1) : 0, prefs.mute ? 0 : prefs.music * (inRun && !live ? .48 : 1), prefs.mute ? 0 : prefs.sfx);
    }
    function timeText(t) {
        return String(Math.floor(t / 60)).padStart(2, "0") + ":" + String(t % 60).padStart(2, "0");
    }
    function navigate(i) {
        if (i === 4) {
            Qt.quit();
            return;
        }
        fromPause = false;
        page = ["paths", "guide", "settings", "scores"][i];
    }
    function start(i, seed = 0) {
        choice = i;
        arena.begin(i, prefs.difficulty, seed);
        page = "fight";
        mix();
    }
    function choose(i) {
        if (page === "paths") {
            start(i);
            return;
        }
        if (page !== "reward" || (!scripted && lock.running))
            return;
        lock.restart();
        arena.select(i, wager);
        choice = 0;
        wager = false;
        if (h.phase === 0)
            page = "fight";
        mix();
    }
    function sync() {
        h = arena.hud;
        if (page !== "fight")
            return;
        if (h.phase === 1) {
            choice = 0;
            wager = false;
            page = "reward";
            lock.restart();
        }
        if (h.phase >= 2) {
            page = "end";
            lock.restart();
            let rows = JSON.parse(prefs.records);
            rows.push({
                score: h.score,
                room: h.cleared,
                mode: h.mode,
                path: h.path,
                kills: h.kills,
                time: h.time,
                seed: h.seed
            });
            rows.sort((a, b) => b.score - a.score);
            prefs.records = JSON.stringify(rows.slice(0, 6));
        }
    }
    function back() {
        if (page === "fight") {
            page = "pause";
            return;
        }
        if (page === "pause") {
            page = "fight";
            return;
        }
        if (page === "reward" || page === "menu")
            return;
        page = page === "settings" && fromPause ? "pause" : "menu";
    }
    function axis(a, b, c, d) {
        return (held[a] || held[b] ? 1 : 0) - (held[c] || held[d] ? 1 : 0);
    }
    onPageChanged: {
        held = {};
        arena.resetInput();
        mix();
        input.forceActiveFocus();
    }
    onActiveChanged: if (!active && live && !scripted)
        page = "pause"
    Component.onCompleted: {
        mix();
        input.forceActiveFocus();
    }
    FrameAnimation {
        running: app.live && !app.scripted
        onTriggered: arena.frame(frameTime, app.axis(Qt.Key_D, Qt.Key_Right, Qt.Key_A, Qt.Key_Left), app.axis(Qt.Key_S, Qt.Key_Down, Qt.Key_W, Qt.Key_Up))
    }
    Item {
        id: input
        width: 1280
        height: 720
        anchors.centerIn: parent
        scale: app.ui
        focus: true
        Keys.onPressed: e => {
            e.accepted = true;
            if (e.isAutoRepeat)
                return;
            let k = e.key, ok = k === Qt.Key_Return || k === Qt.Key_Enter;
            if (k === Qt.Key_F11) {
                if (app.visibility === Window.FullScreen)
                    app.showNormal();
                else
                    app.showFullScreen();
                return;
            }
            if (k === Qt.Key_M) {
                prefs.mute = !prefs.mute;
                return;
            }
            if (k === Qt.Key_Escape) {
                app.back();
                return;
            }
            if (app.page === "menu") {
                menu.handle(k);
                return;
            }
            if (app.live) {
                app.held[k] = true;
                if (k === Qt.Key_Space)
                    arena.press(0);
                if (k === Qt.Key_E)
                    arena.press(1);
                if (k === Qt.Key_Q)
                    arena.press(2);
                if (k === Qt.Key_P)
                    app.back();
                return;
            }
            if (app.page === "paths" || app.page === "reward") {
                if (k === Qt.Key_Left || k === Qt.Key_A)
                    app.choice = (app.choice + 2) % 3;
                if (k === Qt.Key_Right || k === Qt.Key_D)
                    app.choice = (app.choice + 1) % 3;
                if (app.page === "paths") {
                    if (k === Qt.Key_Up || k === Qt.Key_W)
                        prefs.difficulty = (prefs.difficulty + 1) % 3;
                    if (k === Qt.Key_Down || k === Qt.Key_S)
                        prefs.difficulty = (prefs.difficulty + 2) % 3;
                } else {
                    if (k === Qt.Key_R)
                        arena.redraw();
                    if (k === Qt.Key_F && app.h.room < 8 && app.h.left === 1)
                        app.wager = !app.wager;
                }
                if (k >= Qt.Key_1 && k <= Qt.Key_3)
                    app.choose(k - Qt.Key_1);
                if (ok)
                    app.choose(app.choice);
                return;
            }
            if (app.page === "pause" && (ok || k === Qt.Key_P))
                app.back();
            if (app.page === "end" && !lock.running) {
                if (ok)
                    app.start(app.h.path, app.h.seed);
                if (k === Qt.Key_R)
                    app.page = "paths";
            }
        }
        Keys.onReleased: e => {
            if (!e.isAutoRepeat)
                app.held[e.key] = false;
            e.accepted = true;
        }
        Menu {
            id: menu
            anchors.fill: parent
            game: app
            visible: !app.inRun
        }
        Rectangle {
            anchors.fill: parent
            color: "#061820"
            visible: app.inRun
        }
        Arena {
            id: arena
            objectName: "arena"
            visible: app.inRun
            x: 40
            y: 90
            width: 1200
            height: 540
            steady: prefs.steady
            onSound: cue => audio.cue(cue)
            onChanged: app.sync()
        }
        Hud {
            anchors.fill: parent
            visible: app.live
            game: app
            onPause: app.back()
            onCast: i => arena.press(i)
        }
        Rectangle {
            anchors.fill: parent
            visible: !app.live && app.page !== "menu"
            color: app.page === "paths" ? "#ed03161e" : "#db03151d"
            MouseArea {
                anchors.fill: parent
            }
        }
        Choices {
            anchors.fill: parent
            visible: app.page === "paths" || app.page === "reward"
            game: app
            onRedraw: arena.redraw()
        }
        Loader {
            anchors.centerIn: parent
            sourceComponent: app.page === "guide" ? guide : app.page === "settings" ? settings : app.page === "scores" ? scores : app.page === "pause" || app.page === "end" ? result : null
        }
        Text {
            visible: prefs.mute && app.page !== "settings"
            x: 1190
            y: 695
            color: "#ffda94"
            text: "M  静音"
            font.pixelSize: 14
        }
    }
    component Label: Text {
        color: "#deebdf"
        font.family: "Microsoft YaHei"
        font.pixelSize: 19
    }
    component Heading: Label {
        font.family: "KaiTi"
        font.bold: true
        font.pixelSize: 49
        font.letterSpacing: 7
        color: "#ffdda1"
        anchors.horizontalCenter: parent.horizontalCenter
    }
    component Back: E.Action {
        label: "返回   Esc"
        anchors.horizontalCenter: parent.horizontalCenter
        onClicked: app.back()
    }
    Component {
        id: guide
        Column {
            spacing: 24
            width: 890
            Heading {
                text: "裂境行卷"
            }
            Repeater {
                model: ["WASD  /  方向键    八向移动，自动瞄准近处目标。白狐身上的白点是判定中心。", "空格    沿移动方向冲刺。穿过敌人造成伤害，在攻击落下时闪避可回 30 月能。", "E    原地聚怪，约半秒后引爆。冲刺、引爆和完美闪避都能削减首领的架势。", "Q    月能满后清除敌弹，震伤周围敌人，进入 4 秒月蚀，攻速提高 68%。", "阵眼    进入青圈积累进度，离开也会保留。斩首关优先追击带金环的镇守。", "首领    红区填满时攻击。金条蓄满触发破势，首领停手并承受双倍伤害。", "成长    击杀自动升阶，伤害与攻速一起提升。第 3、6 关结束时可觉醒。", "契约    可放弃关间回血，挑战更强的下一关，获胜后再选一项普通强化。"]
                Label {
                    required property string modelData
                    text: modelData
                }
            }
            Back {}
        }
    }
    Component {
        id: settings
        Column {
            width: 560
            spacing: 28
            Heading {
                text: "声音与画面"
            }
            Repeater {
                model: 2
                Row {
                    required property int index
                    spacing: 14
                    property int volume: Math.round(100 * (index ? prefs.sfx : prefs.music))
                    function change(n) {
                        let v = Math.max(0, Math.min(100, volume + n)) * .01;
                        if (index)
                            prefs.sfx = v;
                        else
                            prefs.music = v;
                    }
                    Label {
                        width: 200
                        y: 9
                        text: (parent.index ? "战斗音效    " : "背景音乐    ") + parent.volume + "%"
                    }
                    E.Action {
                        label: "−"
                        width: 140
                        compact: true
                        onClicked: parent.change(-5)
                    }
                    E.Action {
                        label: "＋"
                        width: 140
                        compact: true
                        onClicked: parent.change(5)
                    }
                }
            }
            E.Action {
                width: 530
                label: prefs.mute ? "已静音    M" : "声音开启    M"
                onClicked: prefs.mute = !prefs.mute
            }
            E.Action {
                width: 530
                label: prefs.steady ? "精简动效 · 隐藏伤害数字" : "完整动效 · 显示伤害数字"
                onClicked: prefs.steady = !prefs.steady
            }
            E.Action {
                width: 530
                label: "切换全屏    F11"
                onClicked: app.visibility === Window.FullScreen ? app.showNormal() : app.showFullScreen()
            }
            Back {}
        }
    }
    Component {
        id: scores
        Column {
            width: 900
            spacing: 27
            Heading {
                text: "裂境战绩"
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#a1c4c0"
                text: prefs.records === "[]" ? "完成一次挑战后，这里会记录你的成绩。" : "本机最高六次战绩"
            }
            Repeater {
                model: JSON.parse(prefs.records)
                Label {
                    required property var modelData
                    required property int index
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: (index + 1) + "      " + app.modes[modelData.mode] + " · " + app.styles[modelData.path] + "      " + modelData.room + " / 9 关      " + modelData.kills + " 斩      " + app.timeText(modelData.time) + "       " + modelData.score + " 分     #" + modelData.seed
                }
            }
            Back {}
        }
    }
    Component {
        id: result
        Column {
            width: 930
            spacing: 24
            readonly property bool pause: app.page === "pause"
            Heading {
                text: parent.pause ? "月下暂歇" : app.h.phase === 3 ? "九关尽破" : "止步 · " + app.h.title
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: app.modes[app.h.mode] + "  ·  " + app.styles[app.h.path] + "      通关 " + app.h.cleared + " / 9      " + app.timeText(app.h.time) + "      #" + app.h.seed
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#ffda92"
                text: app.h.score + " 分      " + app.h.kills + " 斩      最高 " + app.h.best + " 连斩      完美闪避 " + app.h.perfect + "      破势 " + app.h.breaks
            }
            Label {
                width: 920
                horizontalAlignment: Text.AlignHCenter
                text: "阶位 " + app.h.rank + "      基础伤害 " + app.h.power + "      攻速 " + app.h.speed + "%      累计承伤 " + app.h.taken
            }
            Label {
                width: 920
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAnywhere
                color: "#9cd5cf"
                text: app.h.build || "尚未获得强化"
            }
            Label {
                width: 920
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 16
                text: app.h.phase === 3 ? "吞月君已退，天光重临。" : app.h.boss ? "瞄准首领冲刺并在近处按 E，破势时开启月蚀。" : app.h.seal ? "在青色阵眼中积攒进度，躲开红区后再回来。" : "空格冲刺    ·    E 原地聚爆    ·    Q 满能月蚀    ·    移动时自动攻击"
            }
            E.Action {
                anchors.horizontalCenter: parent.horizontalCenter
                primary: true
                label: parent.pause ? "继续挑战    Esc" : "同局重试    Enter"
                onClicked: if (parent.pause)
                    app.back()
                else if (!lock.running)
                    app.start(app.h.path, app.h.seed)
            }
            E.Action {
                anchors.horizontalCenter: parent.horizontalCenter
                label: parent.pause ? "声音与画面" : "重选流派    R"
                onClicked: {
                    app.fromPause = parent.pause;
                    app.page = parent.pause ? "settings" : "paths";
                }
            }
            E.Action {
                anchors.horizontalCenter: parent.horizontalCenter
                label: parent.pause ? "放弃本局并返回" : "返回主界面"
                onClicked: app.page = "menu"
            }
        }
    }
}
