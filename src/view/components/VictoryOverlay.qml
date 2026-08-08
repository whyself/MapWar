import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: overlay

    required property var score
    required property int deathCount
    required property int clearTimeMs
    required property real experienceMultiplier
    required property string completedAt

    signal menuRequested()
    signal replayRequested()

    color: Qt.rgba(10 / 255, 45 / 255, 20 / 255, 0.88)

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

    ColumnLayout {
        anchors.centerIn: parent
        width: 440
        spacing: 12

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "作战胜利"
            color: "white"
            font.pixelSize: 34
        }
        Label { Layout.alignment: Qt.AlignHCenter; text: "最终得分：" + overlay.score; color: "#e6f3e8"; font.pixelSize: 20 }
        Label { Layout.alignment: Qt.AlignHCenter; text: "完成时间：" + overlay.completedAt; color: "#d1dfd3" }
        Label { Layout.alignment: Qt.AlignHCenter; text: "经验倍率：" + overlay.experienceMultiplier.toFixed(1) + " 倍"; color: "#d1dfd3" }
        Label { Layout.alignment: Qt.AlignHCenter; text: "通关用时：" + overlay.formatDuration(overlay.clearTimeMs); color: "#d1dfd3" }
        Label { Layout.alignment: Qt.AlignHCenter; text: "死亡次数：" + overlay.deathCount; color: "#d1dfd3" }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            Button {
                text: "返回主菜单"
                Layout.preferredWidth: 150
                Layout.preferredHeight: 48
                onClicked: overlay.menuRequested()
            }
            Button {
                text: "再来一局"
                Layout.preferredWidth: 150
                Layout.preferredHeight: 48
                onClicked: overlay.replayRequested()
            }
        }
    }
}
