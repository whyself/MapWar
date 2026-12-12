import QtQuick
import QtCore
import MapWar.Scene 1.0
import "eclipse" as E

Window {
    id: app
    title: "月蚀行者  ·  月契  /  MapWar 2.0"
    width: Math.min(1280, Screen.desktopAvailableWidth * 0.94)
    height: Math.max(minimumHeight, Math.min(width * 9 / 16, Screen.desktopAvailableHeight * 0.91))
    minimumWidth: 800
    minimumHeight: 500
    color: "#051923"
    visible: true
    property bool inRun: false
    property bool paused: false
    property var stats: ({})
    property var boss: ({})
    property var cards: []
    property var history: []
    property var held: []
    property bool space: false
    property bool attacking: false
    property string lastPick: ""
    property string seed: ""
    property string notice: ""
    Timer {
        id: toast
        interval: 1450
        onTriggered: app.notice = ""
    }
    function tell(message) {
        notice = message;
        toast.restart();
    }
    function refreshOffer() {
        if (phase !== "cards" || !gameController.redraw())
            return;
        audio.cue("parry");
        syncHud();
    }
    property int openingLeft: 0
    property int locked: 0
    property real fractional: 0
    property real frameCost: 16
    property real quality: 1
    property int qualitySamples: 0
    readonly property alias options: prefs
    readonly property real ui: Math.min(width / 1280, height / 720)
    readonly property string phase: !inRun ? "menu" : gameController.victory ? "win" : gameController.playerDead ? "death" : gameController.upgradeChoicePending ? "cards" : paused ? "pause" : "battle"
    Settings {
        id: prefs
        category: "Eclipse"
        property real music: 0.48
        property real sfx: 0.66
        property bool mute: false
        property bool practice: false
        property bool steady: false
        property bool nativeQuality: false
        property real xp: 4
        property real power: 1.6
        property int draws: 2
        onMusicChanged: app.mix()
        onSfxChanged: app.mix()
        onMuteChanged: app.mix()
    }
    function mix() {
        const duck = phase === "pause" || phase === "cards" ? 0.48 : 1;
        audio.mix(phase === "battle" ? (boss.id ? 2 : 1) : 0, prefs.mute ? 0 : prefs.music * duck, prefs.mute ? 0 : prefs.sfx);
    }
    function clock(ms) {
        const secs = Math.floor(ms / 1000);
        return String(Math.floor(secs / 60)).padStart(2, "0") + ":" + String(secs % 60).padStart(2, "0");
    }
    function resetKeys() {
        held = [];
        space = false;
        attacking = false;
    }
    function begin(replay = false) {
        paused = false;
        inRun = false;
        openingLeft = prefs.draws;
        notice = "";
        lastPick = "";
        gameController.startRun(prefs.xp, prefs.draws, prefs.power, prefs.practice, replay);
        seed = gameController.runSeed();
        locked = 0;
        fractional = 0;
        resetKeys();
        field.sync(gameController, 0, true, prefs.steady);
        syncHud();
        inRun = true;
        audio.cue("start");
        input.forceActiveFocus();
    }
    function home() {
        inRun = false;
        paused = false;
        history = gameController.topScores();
        menu.page = 0;
        menu.cursor = 0;
        menu.keyboard = true;
        input.forceActiveFocus();
    }
    function syncHud() {
        stats = gameController.skillStatus();
        const next = gameController.activeBoss();
        if (boss.id || next.id)
            boss = next;
        if (gameController.upgradeChoicePending) {
            const options = gameController.skillUpgradeOptions();
            if (!inRun || cards.length !== options.length || options.some((c, i) => c.id !== cards[i].id || c.effectKey !== cards[i].effectKey))
                cards = options;
        } else if (cards.length)
            cards = [];
    }
    function choose(i) {
        if (phase !== "cards")
            return;
        const chosen = cards[i];
        const ok = i === -1 ? gameController.skipSkillUpgrade() : cards[i] && gameController.chooseSkillUpgrade(cards[i].id);
        if (ok) {
            openingLeft = Math.max(0, openingLeft - 1);
            lastPick = chosen ? chosen.title : "重抽次数 +1";
            audio.cue(chosen?.isEvolution || chosen?.isRelic ? "level" : "choose");
            syncHud();
            if (phase === "battle")
                tell(chosen ? "已获得  ·  " + lastPick : lastPick);
            input.forceActiveFocus();
        }
    }
    function confirm() {
        if (phase === "win" || (phase === "death" && stats.revivals === 0))
            begin();
        else if (phase === "death") {
            gameController.respawn();
            syncHud();
            audio.cue("level");
        } else if (phase === "pause")
            paused = false;
        input.forceActiveFocus();
    }
    function act(dir, dash) {
        if (phase !== "battle" || locked > 0 || !dir)
            return;
        if (dash) {
            if (gameController["dash" + dir]())
                locked = 220;
            else if (!stats.dashUnlocked)
                tell("冲刺尚未解锁");
            else if (stats.dashCooldownRemainingMs > 0)
                tell("冲刺正在恢复");
        } else
            gameController["move" + dir]();
        if (phase !== "battle" || dash) {
            field.sync(gameController, 0, false, prefs.steady);
            syncHud();
        }
    }
    function direction(k) {
        if (k === Qt.Key_W || k === Qt.Key_Up)
            return "Up";
        if (k === Qt.Key_S || k === Qt.Key_Down)
            return "Down";
        if (k === Qt.Key_A || k === Qt.Key_Left)
            return "Left";
        if (k === Qt.Key_D || k === Qt.Key_Right)
            return "Right";
        return "";
    }
    function key(k) {
        if (k === Qt.Key_F11) {
            if (visibility === Window.FullScreen)
                showNormal();
            else
                showFullScreen();
            return;
        }
        if (k === Qt.Key_M) {
            prefs.mute = !prefs.mute;
            return;
        }
        if (phase === "menu") {
            menu.handle(k);
            return;
        }
        const enter = k === Qt.Key_Return || k === Qt.Key_Enter;
        if (phase === "cards") {
            if (k >= Qt.Key_1 && k <= Qt.Key_3)
                choose(k - Qt.Key_1);
            else if (k === Qt.Key_R)
                refreshOffer();
            else if (k === Qt.Key_0)
                choose(-1);
            return;
        }
        if (phase !== "battle") {
            if (enter || (phase === "pause" && k === Qt.Key_Escape))
                confirm();
            else if (k === Qt.Key_T)
                begin(true);
            else if (k === Qt.Key_H)
                home();
            return;
        }
        if (k === Qt.Key_Escape) {
            paused = true;
            return;
        }
        if (k === Qt.Key_J) {
            attacking = true;
            if (!locked && gameController.melee())
                field.sync(gameController, 0, false, prefs.steady);
            return;
        }
        if (k === Qt.Key_Q) {
            if (!gameController.moonfall())
                tell("月能不足  ·  攻击或拾取月魄充能");
            else {
                field.sync(gameController, 0, false, prefs.steady);
                syncHud();
            }
            return;
        }
        if (k === Qt.Key_E) {
            if (!gameController.explosion())
                tell(stats.explosionUnlocked ? "爆炸正在恢复" : "爆炸尚未解锁");
            return;
        }
        if (k === Qt.Key_Space) {
            space = true;
            act(direction(held[held.length - 1]), true);
            return;
        }
        const d = direction(k);
        if (d) {
            held = held.concat([k]);
            act(d, space);
        }
    }
    onActiveChanged: {
        if (!active) {
            resetKeys();
            if (phase === "battle")
                paused = true;
        }
    }
    onPhaseChanged: {
        resetKeys();
        mix();
        if (phase === "win" || phase === "death")
            audio.cue(phase);
        if (phase === "cards" || phase === "death" || phase === "win" || phase === "pause")
            syncHud();
    }
    onBossChanged: mix()
    property int lastChain: 0
    onStatsChanged: {
        const chain = stats.chain || 0;
        if (chain > lastChain && chain >= 3 && Math.floor(chain / 3) > Math.floor(lastChain / 3))
            audio.cue("chain");
        lastChain = chain;
    }
    Component.onCompleted: {
        home();
        mix();
    }
    FrameAnimation {
        running: app.phase === "battle"
        onTriggered: {
            // Hysteresis keeps changes rare during fights. Menus stay at native resolution.
            app.frameCost = .94 * app.frameCost + .06 * Math.min(80, frameTime * 1000);
            if (++app.qualitySamples >= 65) {
                app.qualitySamples = 0;
                if (app.frameCost > 23)
                    app.quality = Math.max(.68, app.quality - .16);
                else if (app.frameCost < 15)
                    app.quality = Math.min(1, app.quality + .08);
            }
            const ms = Math.min(66, frameTime * 1000) + app.fractional;
            const dt = Math.floor(ms);
            app.fractional = ms - dt;
            app.locked = Math.max(0, app.locked - dt);
            gameController.update(dt);
            if (app.attacking && app.locked <= 0 && app.phase === "battle")
                gameController.melee();
            if (app.held.length && !app.space)
                app.act(app.direction(app.held[app.held.length - 1]), false);
            field.sync(gameController, dt, false, prefs.steady);
            if (currentFrame % 3 === 0 || app.phase !== "battle")
                app.syncHud();
        }
    }
    Item {
        id: input
        anchors.fill: parent
        focus: true
        Keys.onPressed: e => {
            if (!e.isAutoRepeat)
                app.key(e.key);
            e.accepted = true;
        }
        Keys.onReleased: e => {
            if (e.isAutoRepeat)
                return;
            if (e.key === Qt.Key_J)
                app.attacking = false;
            if (e.key === Qt.Key_Space)
                app.space = false;
            app.held = app.held.filter(k => k !== e.key);
            e.accepted = true;
        }
        BattleField {
            id: field
            objectName: "field"
            // Cap only the CPU-painted scene. Keep the HUD, text and card art at native resolution.
            readonly property real extent: prefs.nativeQuality ? 1 : Math.max(.55, app.quality * Math.min(1, 1440 / (app.width * Screen.devicePixelRatio), 810 / (app.height * Screen.devicePixelRatio)))
            anchors.centerIn: parent
            width: parent.width * extent
            height: parent.height * extent
            scale: 1 / extent
            smooth: true
            visible: app.inRun
            onSound: cue => audio.cue(cue)
        }
        Item {
            width: app.width / app.ui
            height: app.height / app.ui
            scale: app.ui
            anchors.centerIn: parent
            E.Hud {
                anchors.fill: parent
                game: app
                visible: app.phase === "battle"
            }
            E.Cards {
                anchors.fill: parent
                game: app
                visible: app.phase === "cards"
            }
            E.Interlude {
                anchors.fill: parent
                game: app
                visible: ["death", "win", "pause"].includes(app.phase)
            }
            E.Menu {
                id: menu
                objectName: "menu"
                anchors.fill: parent
                game: app
                visible: !app.inRun
            }
        }
    }
}
