// HUD 核心战斗面板，显示玩家主要战斗数值和主操作按钮。
//
import QtQuick

Item {
    id: core

    required property var gameController
    required property var skillStatus
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    width: 282
    height: 160

    CyberPanel {
        anchors.fill: parent
        eyebrow: ""
        title: "战斗核心"
        badgeText: "等级 " + String(core.gameController.playerLevel)
            + "  ·  阵亡 " + String(core.gameController.playerDeathCount)
        glassOpacity: 0.58
        fontFamily: core.fontFamily

        Item {
            anchors.fill: parent

            Row {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 17
                Text {
                    text: "生命"
                    color: "#A9C1CF"
                    font.family: core.fontFamily
                    font.pixelSize: 12
                    font.weight: Font.Bold
                    font.letterSpacing: 1.0
                }
                Item { width: parent.width - 150; height: 1 }
                Text {
                    text: core.gameController.playerHp + " / " + core.gameController.playerMaxHp
                    color: "#EAF4FA"
                    font.family: core.fontFamily
                    font.pixelSize: 13
                    font.weight: Font.Bold
                }
            }

            CyberProgressBar {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.topMargin: 19
                height: 14
                from: 0
                to: Math.max(1, core.gameController.playerMaxHp)
                value: core.gameController.playerHp
                damageTailValue: value
                segmented: true
            }

            Row {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.topMargin: 41
                height: 16
                Text {
                    text: "经验"
                    color: "#718CF4"
                    font.family: core.fontFamily
                    font.pixelSize: 12
                    font.weight: Font.Bold
                    font.letterSpacing: 1.0
                }
                Item { width: parent.width - 120; height: 1 }
                Text {
                    readonly property real experienceRatio: core.gameController.playerExperienceToNextLevel > 0
                        ? core.gameController.playerExperience / core.gameController.playerExperienceToNextLevel : 1
                    text: Math.round(experienceRatio * 100) + "%"
                    color: "#B8CEDA"
                    font.family: core.fontFamily
                    font.pixelSize: 11
                    font.weight: Font.Bold
                }
            }

            CyberProgressBar {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.topMargin: 61
                height: 7
                from: 0
                to: Math.max(1, core.gameController.playerExperienceToNextLevel)
                value: core.gameController.playerExperienceToNextLevel > 0
                    ? core.gameController.playerExperience : 1
                fillColor: "#718CF4"
                fillEndColor: "#5FE5FF"
                tailColor: "#718CF4"
            }

            Row {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.topMargin: 80
                height: 22
                spacing: 5

                Repeater {
                    model: [
                        { label: "攻击", value: String(core.skillStatus.attackPower || 0) },
                        { label: "攻速", value: (1000 / Math.max(1, core.skillStatus.attackCooldownMs || 1)).toFixed(1) },
                        { label: "移速", value: (1000 / Math.max(1, core.skillStatus.moveCooldownMs || 1)).toFixed(1) }
                    ]
                    Item {
                        id: statItem
                        required property var modelData
                        required property int index
                        width: 80
                        height: 22

                        Row {
                            anchors.centerIn: parent
                            spacing: 5
                            Text {
                                text: modelData.label
                                color: "#5FE5FF"
                                font.family: core.fontFamily
                                font.pixelSize: 11
                                font.weight: Font.Bold
                            }
                            Text {
                                text: modelData.value
                                color: statItem.index === 0 ? "#EAF4FA" : "#9FE8FF"
                                font.family: core.fontFamily
                                font.pixelSize: 12
                                font.weight: Font.Bold
                            }
                        }

                        Rectangle {
                            visible: statItem.index < 2
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            width: 1
                            height: 14
                            color: "#5FE5FF"
                            opacity: 0.28
                        }
                    }
                }
            }

        }
    }
}
