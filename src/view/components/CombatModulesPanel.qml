// HUD 战斗模块列表，显示技能是否解锁、是否进化以及冷却/就绪状态。
//
import QtQuick

Item {
    id: modules

    required property var skillStatus
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    width: 282
    height: 194

    CyberPanel {
        anchors.fill: parent
        eyebrow: ""
        title: "作战模块"
        glassOpacity: 0.58
        fontFamily: modules.fontFamily

        Column {
            anchors.fill: parent
            spacing: 5

            SkillModuleRow {
                width: parent.width
                height: 42
                keycap: "空格"
                label: modules.skillStatus.dashName || "冲刺"
                unlocked: modules.skillStatus.dashUnlocked || false
                evolved: modules.skillStatus.advancedDash || false
                cooldownMs: modules.skillStatus.dashCooldownMs || 1
                remainingMs: modules.skillStatus.dashCooldownRemainingMs || 0
                accent: "#5FE5FF"
                fontFamily: modules.fontFamily
            }
            SkillModuleRow {
                width: parent.width
                height: 42
                keycap: "E"
                label: modules.skillStatus.explosionName || "爆炸"
                unlocked: modules.skillStatus.explosionUnlocked || false
                evolved: modules.skillStatus.advancedExplosion || false
                cooldownMs: modules.skillStatus.explosionCooldownMs || 1
                remainingMs: modules.skillStatus.explosionCooldownRemainingMs || 0
                accent: "#A998FF"
                fontFamily: modules.fontFamily
            }
            SkillModuleRow {
                width: parent.width
                height: 42
                keycap: "被动"
                label: "反击"
                unlocked: modules.skillStatus.retributionUnlocked || false
                cooldownMs: modules.skillStatus.retributionCooldownMs || 1
                remainingMs: modules.skillStatus.retributionCooldownRemainingMs || 0
                accent: "#8EA8FF"
                fontFamily: modules.fontFamily
            }
        }
    }
}
