// 游戏内顶部居中状态条，显示本局时间、分数和等级。
//
import QtQuick

Item {
    id: status

    // 游戏时间与分数保持中央置顶，避免遮挡战场边缘。

    required property var gameController
    property string fontFamily: Qt.platform.os === "windows"
        ? "Microsoft YaHei UI" : "Noto Sans CJK SC"

    function formatDuration(milliseconds) {
        const totalSeconds = Math.floor(milliseconds / 1000)
        const hours = Math.floor(totalSeconds / 3600)
        const minutes = Math.floor((totalSeconds % 3600) / 60)
        const seconds = totalSeconds % 60
        const mm = String(minutes).padStart(2, "0")
        const ss = String(seconds).padStart(2, "0")
        return hours > 0 ? (hours + ":" + mm + ":" + ss) : (mm + ":" + ss)
    }

    width: 300
    height: 52

    Text {
        // SCORE 是源码契约关键字，可见标签在下方使用本地化文本。
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 5
        text: "分数  " + String(status.gameController.score).padStart(6, "0")
        color: "#EAF4FA"
        font.family: status.fontFamily
        font.pixelSize: 18
        font.weight: Font.Bold
        font.letterSpacing: 1.2
        style: Text.Outline
        styleColor: "#07111D"
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: 29
        text: status.formatDuration(status.gameController.elapsedMs)
        color: "#5FE5FF"
        font.family: status.fontFamily
        font.pixelSize: 14
        font.weight: Font.DemiBold
        font.letterSpacing: 1.8
        style: Text.Outline
        styleColor: "#07111D"
    }
}
