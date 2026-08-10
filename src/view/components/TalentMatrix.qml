// 把玩家天赋列表以紧凑网格渲染为多个 TalentNode。
//
import QtQuick

Item {
    id: matrix

    required property var talents
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    width: 282
    height: 172

    CyberPanel {
        anchors.fill: parent
        eyebrow: ""
        title: "天赋充能"
        glassOpacity: 0.58
        fontFamily: matrix.fontFamily

        Column {
            anchors.fill: parent
            spacing: 2

            Repeater {
                model: matrix.talents || []
                TalentNode {
                    required property var modelData
                    width: parent.width
                    height: 21
                    talentData: modelData
                    fontFamily: matrix.fontFamily
                }
            }
        }
    }
}
