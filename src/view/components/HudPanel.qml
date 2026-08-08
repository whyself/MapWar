import QtQuick
import QtQuick.Controls

Item {
    id: hud
    required property var gameController
    required property var skillStatus
    required property string facingDirection

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: 12
        width: 300
        height: 160
        color: "#19211d"
        border.color: "#33443b"
        radius: 6

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text { color: "white"; font.pixelSize: 18; text: "等级 " + hud.gameController.playerLevel + "   生命 " + hud.gameController.playerHp + " / " + hud.gameController.playerMaxHp }
            ProgressBar { width: parent.width; height: 10; from: 0; to: hud.gameController.playerExperienceToNextLevel; value: hud.gameController.playerExperience }
            Text { color: "#d8e8d2"; font.pixelSize: 13; text: "经验 " + hud.gameController.playerExperience + " / " + hud.gameController.playerExperienceToNextLevel }
            Text { color: "#f1c46a"; font.pixelSize: 13; text: "分数 " + hud.gameController.score + "   死亡 " + hud.gameController.playerDeathCount }
            Text {
                color: "#9eb4a8"
                font.pixelSize: 13
                text: "攻击 " + (hud.skillStatus.attackPower || 0)
                    + "  攻速 " + (1000 / Math.max(1, hud.skillStatus.attackCooldownMs || 1)).toFixed(1) + "/秒"
                    + "  移速 " + (1000 / Math.max(1, hud.skillStatus.moveCooldownMs || 1)).toFixed(1) + "/秒"
            }
            Text { color: "#9eb4a8"; font.pixelSize: 13; text: "摄像机 " + hud.gameController.cameraX + ", " + hud.gameController.cameraY }
        }
    }

    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 12
        width: 278
        height: 202
        color: "#19211d"
        border.color: "#33443b"
        radius: 6

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8
            Text { color: "#f5fff1"; font.pixelSize: 14; text: "技能" }
            SkillCooldownBar {
                width: parent.width
                unlocked: hud.skillStatus.dashUnlocked || false
                label: hud.skillStatus.dashUnlocked ? ("空格+方向 " + (hud.skillStatus.dashName || "冲刺")) : "空格+方向 未解锁"
                cooldownMs: hud.skillStatus.dashCooldownMs || 1
                remainingMs: hud.skillStatus.dashCooldownRemainingMs || 0
            }
            SkillCooldownBar {
                width: parent.width
                unlocked: hud.skillStatus.explosionUnlocked || false
                label: hud.skillStatus.explosionUnlocked ? ("E " + (hud.skillStatus.explosionName || "爆炸")) : "E 未解锁"
                cooldownMs: hud.skillStatus.explosionCooldownMs || 1
                remainingMs: hud.skillStatus.explosionCooldownRemainingMs || 0
            }
            SkillCooldownBar {
                width: parent.width
                unlocked: hud.skillStatus.retributionUnlocked || false
                ready: hud.skillStatus.retributionReady || false
                label: hud.skillStatus.retributionUnlocked
                    ? ("反击 总冷却 " + ((hud.skillStatus.retributionCooldownMs || 0) / 1000).toFixed(1) + "秒")
                    : "反击 未解锁"
                cooldownMs: hud.skillStatus.retributionCooldownMs || 1
                remainingMs: hud.skillStatus.retributionCooldownRemainingMs || 0
            }
            Text { color: "#9eb4a8"; font.pixelSize: 12; text: "反伤 " + Math.round((hud.skillStatus.thornsPercent || 0) * 100) + "%  毒 " + (hud.skillStatus.poisonDamagePerSecond || 0) + "/秒" }
            Text { color: "#9eb4a8"; font.pixelSize: 12; text: "吸血 " + Math.round((hud.skillStatus.lifeStealPercent || 0) * 100) + "%  面向 " + hud.facingDirection }
        }
    }

    component SkillCooldownBar: Item {
        property string label: ""
        property bool unlocked: true
        property int cooldownMs: 1
        property int remainingMs: 0
        property bool ready: unlocked && remainingMs <= 0
        property real readyRatio: !unlocked ? 0 : (cooldownMs <= 0 ? 1 : 1 - Math.max(0, remainingMs) / cooldownMs)
        height: 28
        Rectangle {
            anchors.fill: parent
            color: "#0f1712"
            border.color: !unlocked ? "#405149" : (ready ? "#89e68c" : "#405149")
            radius: 4
        }
        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width * Math.max(0, Math.min(1, readyRatio))
            color: !unlocked ? "#26322c" : (ready ? "#3c9a4d" : "#2f6f86")
            radius: 4
        }
        Text {
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 12
            text: label + (!unlocked ? "" : (ready ? " 已就绪" : " 剩余" + (remainingMs / 1000).toFixed(1) + "秒"))
        }
    }
}
