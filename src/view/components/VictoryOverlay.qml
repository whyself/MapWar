// 胜利弹窗，展示分数、耗时、死亡次数等结果并提供返回菜单操作。
//
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: overlay

    required property var score
    required property int deathCount
    required property int clearTimeMs
    required property real experienceMultiplier
    required property string completedAt
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    signal menuRequested()
    signal replayRequested()

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.78)
    }

    MouseArea {
        anchors.fill: parent
    }

    Rectangle {
        width: 520
        height: 384
        anchors.centerIn: parent
        radius: 10
        color: "transparent"
        border.width: 1
        border.color: "#72F2D2"
        opacity: 0.24
    }

    CyberPanel {
        id: panel
        width: Math.min(parent.width - 32, 500)
        height: Math.min(parent.height - 32, 364)
        anchors.centerIn: parent
        eyebrow: "RUN COMPLETE"
        title: "作战胜利"
        badgeText: "MISSION CLEAR"
        accent: "#72F2D2"
        surfaceTop: "#102A32"
        surfaceBottom: "#07151F"
        glassOpacity: 0.97
        fontFamily: overlay.fontFamily
        contentMargins: 18

        ColumnLayout {
            anchors.fill: parent
            spacing: 10

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 52

                Text {
                    anchors.centerIn: parent
                    text: "作战胜利"
                    color: "#EAF4FA"
                    font.family: overlay.fontFamily
                    font.pixelSize: 31
                    font.weight: Font.Black
                    style: Text.Outline
                    styleColor: "#07111D"
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: "#72F2D2"
                opacity: 0.32
            }

            GridLayout {
                Layout.fillWidth: true
                columns: 2
                columnSpacing: 18
                rowSpacing: 6

                Text { text: "最终得分"; color: "#90AEBB"; font.family: overlay.fontFamily; font.pixelSize: 14 }
                Text { text: overlay.score; color: "#EAF4FA"; font.family: overlay.fontFamily; font.pixelSize: 17; font.weight: Font.DemiBold; horizontalAlignment: Text.AlignRight; Layout.fillWidth: true }
                Text { text: "完成时间"; color: "#90AEBB"; font.family: overlay.fontFamily; font.pixelSize: 14 }
                Text { text: overlay.completedAt; color: "#C8DCE4"; font.family: overlay.fontFamily; font.pixelSize: 14; horizontalAlignment: Text.AlignRight; Layout.fillWidth: true; elide: Text.ElideLeft }
                Text { text: "经验倍率"; color: "#90AEBB"; font.family: overlay.fontFamily; font.pixelSize: 14 }
                Text { text: overlay.experienceMultiplier.toFixed(1) + " 倍"; color: "#C8DCE4"; font.family: overlay.fontFamily; font.pixelSize: 14; horizontalAlignment: Text.AlignRight; Layout.fillWidth: true }
                Text { text: "通关用时"; color: "#90AEBB"; font.family: overlay.fontFamily; font.pixelSize: 14 }
                Text { text: overlay.formatDuration(overlay.clearTimeMs); color: "#C8DCE4"; font.family: overlay.fontFamily; font.pixelSize: 14; horizontalAlignment: Text.AlignRight; Layout.fillWidth: true }
                Text { text: "死亡次数"; color: "#90AEBB"; font.family: overlay.fontFamily; font.pixelSize: 14 }
                Text { text: overlay.deathCount; color: "#C8DCE4"; font.family: overlay.fontFamily; font.pixelSize: 14; horizontalAlignment: Text.AlignRight; Layout.fillWidth: true }
            }

            Item { Layout.fillHeight: true }

            RowLayout {
                Layout.fillWidth: true
                spacing: 10

                FrostMenuButton {
                    Layout.fillWidth: true
                    text: "返回主菜单"
                    fontFamily: overlay.fontFamily
                    onClicked: overlay.menuRequested()
                }

                FrostMenuButton {
                    Layout.fillWidth: true
                    primary: true
                    text: "再来一局"
                    fontFamily: overlay.fontFamily
                    onClicked: overlay.replayRequested()
                }
            }
        }
    }

    function formatDuration(milliseconds) {
        const totalSeconds = Math.floor(milliseconds / 1000)
        const hours = Math.floor(totalSeconds / 3600)
        const minutes = Math.floor((totalSeconds % 3600) / 60)
        const seconds = totalSeconds % 60
        const paddedMinutes = String(minutes).padStart(2, "0")
        const paddedSeconds = String(seconds).padStart(2, "0")
        return hours > 0 ? (hours + ":" + paddedMinutes + ":" + paddedSeconds)
                         : (minutes + ":" + paddedSeconds)
    }
}
