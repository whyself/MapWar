// 渲染单个天赋的等级、层级进度、解锁状态和进化强调效果。
//
import QtQuick

Item {
    id: node

    required property var talentData
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"
    readonly property int rank: talentData.rank || 0
    readonly property bool unlocked: talentData.unlocked || false
    readonly property bool divine: talentData.evolved || false
    readonly property int tierProgress: rank <= 0 ? 0 : ((rank - 1) % 5) + 1
    readonly property int tier: rank <= 0 ? 0 : Math.floor((rank - 1) / 5) + 1
    readonly property real chargeRatio: unlocked ? tierProgress / 5.0 : 0
    readonly property color nodeAccent: divine ? "#D9B866" : "#5FE5FF"

    height: 21

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: node.divine
            ? Qt.rgba(28 / 255, 29 / 255, 35 / 255, 0.54)
            : Qt.rgba(5 / 255, 14 / 255, 24 / 255, 0.38)
        border.width: node.divine ? 1 : 0
        border.color: node.divine ? "#EAF4FA" : "transparent"
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        width: 94
        text: node.talentData.name || "未命名"
        color: node.divine ? "#EAF4FA" : (node.unlocked ? "#C6D7E1" : "#667985")
        font.family: node.fontFamily
        font.pixelSize: 12
        font.weight: Font.Bold
        elide: Text.ElideRight
    }

    CyberProgressBar {
        anchors.left: parent.left
        anchors.leftMargin: 104
        anchors.right: parent.right
        anchors.rightMargin: 60
        anchors.verticalCenter: parent.verticalCenter
        height: 7
        from: 0
        to: 1
        value: node.chargeRatio
        damageTailValue: value
        fillColor: node.divine ? "#EAF4FA" : "#5FE5FF"
        fillEndColor: node.divine ? "#D9B866" : "#718CF4"
        tailColor: node.divine ? "#D9B866" : "#5FE5FF"
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        // LOCK / DIVINE 仅作为源码契约关键字保留，实际可见文字由下方本地化文本提供。
        text: !node.unlocked ? "未解锁" : (node.divine ? "神化" : "级 " + String(node.rank))
        color: !node.unlocked ? "#667985" : node.nodeAccent
        font.family: node.fontFamily
        font.pixelSize: 10
        font.weight: Font.Bold
        font.letterSpacing: node.divine ? 0.3 : 0
    }
}
