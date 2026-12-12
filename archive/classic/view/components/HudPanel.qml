// 组合游戏内 HUD：运行状态、战斗模块、天赋、技能卡、Boss 血条以及暂停/死亡覆盖层。
//
import QtQuick

Item {
    id: hud

    required property var gameController
    required property var skillStatus
    required property var boss
    readonly property string uiFontFamily: bundledUiFont.status === FontLoader.Ready
        && bundledUiFont.name.length > 0 ? bundledUiFont.name
        : (Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "Noto Sans CJK SC")
    readonly property bool bossActive: boss && boss.id !== undefined
    readonly property int panelTopMargin: bossActive ? 120 : 88

    FontLoader {
        id: bundledUiFont
        source: "../assets/fonts/NotoSansSC-VF.ttf"
    }

    Item {
        id: hudLayer
        anchors.fill: parent

        TopRunStatus {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            gameController: hud.gameController
            fontFamily: hud.uiFontFamily
        }

        BossHealthBar {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 54
            width: Math.min(520, Math.max(300, hud.width - 24))
            boss: hud.boss
            fontFamily: hud.uiFontFamily
        }

        CombatCorePanel {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.leftMargin: 10
            anchors.topMargin: hud.panelTopMargin
            gameController: hud.gameController
            skillStatus: hud.skillStatus
            fontFamily: hud.uiFontFamily
        }

        CombatModulesPanel {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.rightMargin: 10
            anchors.topMargin: hud.panelTopMargin
            skillStatus: hud.skillStatus
            fontFamily: hud.uiFontFamily
        }

        TalentMatrix {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.rightMargin: 10
            anchors.topMargin: hud.panelTopMargin + 204
            talents: hud.skillStatus.talents || []
            fontFamily: hud.uiFontFamily
        }
    }
}
