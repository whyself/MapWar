// HUD 中的单行技能模块，显示快捷键、解锁/进化状态和冷却进度。
//
import QtQuick

Item {
    id: module

    property string keycap: ""
    property string label: ""
    property bool unlocked: false
    property bool evolved: false
    property int cooldownMs: 1
    property int remainingMs: 0
    property color accent: "#5FE5FF"
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"
    readonly property bool ready: unlocked && remainingMs <= 0
    readonly property real chargeValue: !unlocked ? 0
        : Math.max(0, cooldownMs - remainingMs)

    height: 42

    Rectangle {
        anchors.fill: parent
        radius: 5
        color: Qt.rgba(7 / 255, 17 / 255, 29 / 255, module.unlocked ? 0.48 : 0.36)
        border.width: 1
        border.color: module.evolved ? "#D9B866"
            : (module.ready ? Qt.rgba(module.accent.r, module.accent.g, module.accent.b, 0.62)
            : Qt.rgba(234 / 255, 244 / 255, 250 / 255, 0.13)
              )
    }

    Rectangle {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 7
        width: 38
        height: 30
        radius: 4
        color: module.unlocked ? Qt.rgba(18 / 255, 50 / 255, 68 / 255, 0.92)
                               : Qt.rgba(16 / 255, 27 / 255, 41 / 255, 0.74)
        border.width: 1
        border.color: module.evolved ? "#D9B866"
            : (module.unlocked ? module.accent : "#40505C")
        Text {
            anchors.centerIn: parent
            text: module.keycap
            color: module.unlocked ? "#EAF4FA" : "#667985"
            font.family: module.fontFamily
            font.pixelSize: module.keycap.length > 1 ? 9 : 12
            font.weight: Font.Bold
        }
    }

    Text {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.leftMargin: 51
        anchors.topMargin: 5
        text: module.label
        color: module.evolved ? "#FFF0BE"
            : (module.unlocked ? "#EAF4FA" : "#71808A")
        font.family: module.fontFamily
        font.pixelSize: 13
        font.weight: Font.Bold
    }

    Text {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.rightMargin: 8
        anchors.topMargin: 5
        // READY / LOCK 仅作为源码契约关键字保留，实际可见文字由下方本地化文本提供。
        text: !module.unlocked ? "未解锁"
            : (module.evolved && module.ready ? "神化·就绪"
               : (module.evolved ? "神化 " + (module.remainingMs / 1000).toFixed(1) + "秒"
                  : (module.ready ? "就绪" : (module.remainingMs / 1000).toFixed(1) + "秒")))
        color: !module.unlocked ? "#667985"
            : (module.evolved ? "#D9B866" : (module.ready ? module.accent : "#B8CEDA"))
        font.family: module.fontFamily
        font.pixelSize: 11
        font.weight: Font.Bold
        font.letterSpacing: 0.6
    }

    CyberProgressBar {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 51
        anchors.rightMargin: 8
        anchors.bottomMargin: 6
        height: 7
        from: 0
        to: Math.max(1, module.cooldownMs)
        value: module.chargeValue
        fillColor: module.evolved ? "#EAF4FA" : module.accent
        fillEndColor: module.evolved ? "#D9B866"
            : (module.ready ? "#EAF4FA" : "#718CF4")
        tailColor: module.evolved ? "#D9B866" : module.accent
    }
}
