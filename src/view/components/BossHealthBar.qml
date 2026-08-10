// Boss 表现组件：跟踪当前 Boss，显示延迟掉血尾迹，并展示蓄力和落地反馈。
//
import QtQuick

Item {
    id: bar

    required property var boss
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"
    property int trackedBossId: -1
    property real damageTailValue: 0
    readonly property bool hasBoss: boss && boss.id !== undefined
    readonly property bool windingUp: hasBoss && (boss.areaWindupRemainingMs || 0) > 0
    readonly property real hpRatio: hasBoss ? boss.hp / Math.max(1, boss.maxHp) : 0

    visible: hasBoss
    width: 520
    height: 50

    onBossChanged: {
        if (!hasBoss) {
            trackedBossId = -1
            damageTailValue = 0
            return
        }
        if (trackedBossId !== boss.id || boss.hp >= damageTailValue) {
            tailAnimation.stop()
            trackedBossId = boss.id
            damageTailValue = boss.hp
        } else if (boss.hp < damageTailValue) {
            tailAnimation.from = damageTailValue
            tailAnimation.to = boss.hp
            tailAnimation.restart()
        }
    }

    NumberAnimation {
        id: tailAnimation
        target: bar
        property: "damageTailValue"
        duration: 380
        easing.type: Easing.OutCubic
    }

    CyberPanel {
        anchors.fill: parent
        eyebrow: ""
        title: ""
        badgeText: ""
        accent: bar.windingUp ? "#D767B2" : "#8E73FF"
        fontFamily: bar.fontFamily
        contentMargins: 10

        Item {
            anchors.fill: parent

            Text {
                id: bossName
                anchors.left: parent.left
                anchors.top: parent.top
                text: bar.hasBoss ? bar.boss.name : ""
                color: "#EAF4FA"
                font.family: bar.fontFamily
                font.pixelSize: 10
                font.weight: Font.Bold
            }

            Text {
                anchors.right: parent.right
                anchors.top: parent.top
                text: bar.hasBoss ? ("等级 " + String(bar.boss.level || 1)) : ""
                color: bar.windingUp ? "#F1A7D3" : "#C8BEFF"
                font.family: bar.fontFamily
                font.pixelSize: 9
                font.weight: Font.Bold
                font.letterSpacing: 0.7
            }

            CyberProgressBar {
                id: healthTrack
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 13
                from: 0
                to: bar.hasBoss ? Math.max(1, bar.boss.maxHp) : 1
                value: bar.hasBoss ? bar.boss.hp : 0
                damageTailValue: bar.damageTailValue
                fillColor: "#8E73FF"
                fillEndColor: "#D767B2"
                tailColor: "#EAF4FA"
                segmented: true
            }

            Text {
                anchors.left: parent.left
                anchors.leftMargin: 7
                anchors.verticalCenter: healthTrack.verticalCenter
                text: bar.windingUp ? "区域预警" : "生命"
                color: "#EAF4FA"
                font.family: bar.fontFamily
                font.pixelSize: 8
                font.weight: Font.Bold
                font.letterSpacing: 0.8
            }

            Text {
                anchors.right: parent.right
                anchors.rightMargin: 7
                anchors.verticalCenter: healthTrack.verticalCenter
                text: bar.hasBoss ? (bar.boss.hp + " / " + bar.boss.maxHp) : ""
                color: "#EAF4FA"
                font.family: bar.fontFamily
                font.pixelSize: 9
                font.weight: Font.DemiBold
            }
        }
    }

    SequentialAnimation on opacity {
        running: bar.hasBoss && bar.hpRatio > 0 && bar.hpRatio <= 0.20
        loops: Animation.Infinite
        NumberAnimation { from: 1.0; to: 0.78; duration: 700; easing.type: Easing.InOutSine }
        NumberAnimation { from: 0.78; to: 1.0; duration: 700; easing.type: Easing.InOutSine }
    }
}
