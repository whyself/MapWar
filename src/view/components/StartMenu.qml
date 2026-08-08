import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: menu

    required property real experienceMultiplier
    required property real musicVolume
    required property real effectsVolume
    required property bool muted
    required property var historyRecords
    required property bool historyVisible

    signal startRequested()
    signal historyRequested()
    signal historyBackRequested()
    signal experienceMultiplierSelected(real value)
    signal musicVolumeSelected(real value)
    signal effectsVolumeSelected(real value)
    signal mutedSelected(bool value)

    color: "#202522"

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
        visible: !menu.historyVisible
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 680)
        spacing: 12

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "MapWar 作战大厅"
            color: "white"
            font.pixelSize: 30
        }

        GroupBox {
            title: "开始游戏"
            Layout.fillWidth: true
            ColumnLayout {
                anchors.fill: parent
                Label {
                    text: "击败 100 级最终 Boss 即可通关。"
                    color: "#d7ddd9"
                }
                RowLayout {
                    Layout.fillWidth: true
                    Button {
                        text: "开始游戏"
                        Layout.preferredWidth: 180
                        Layout.preferredHeight: 48
                        onClicked: menu.startRequested()
                    }
                    Button {
                        text: "历史战绩"
                        Layout.preferredWidth: 140
                        Layout.preferredHeight: 48
                        onClicked: menu.historyRequested()
                    }
                    Item { Layout.fillWidth: true }
                }
            }
        }

        GroupBox {
            title: "难度设置"
            Layout.fillWidth: true
            ColumnLayout {
                anchors.fill: parent
                Label {
                    text: "经验获取倍率：" + menu.experienceMultiplier.toFixed(1) + " 倍"
                    color: "#d7ddd9"
                }
                Slider {
                    Layout.fillWidth: true
                    from: 0.1
                    to: 10.0
                    stepSize: 0.1
                    value: menu.experienceMultiplier
                    onMoved: menu.experienceMultiplierSelected(value)
                }
                Label {
                    text: "倍率越高，升级和 Boss 出现越快。范围 0.1～10.0 倍。"
                    color: "#aeb8b2"
                }
            }
        }

        GroupBox {
            title: "媒体设置"
            Layout.fillWidth: true
            GridLayout {
                anchors.fill: parent
                columns: 2
                columnSpacing: 12
                rowSpacing: 8

                Label { text: "背景音乐音量"; color: "#d7ddd9" }
                Slider {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    stepSize: 0.05
                    value: menu.musicVolume
                    enabled: !menu.muted
                    onMoved: menu.musicVolumeSelected(value)
                }
                Label { text: "游戏音效音量"; color: "#d7ddd9" }
                Slider {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    stepSize: 0.05
                    value: menu.effectsVolume
                    enabled: !menu.muted
                    onMoved: menu.effectsVolumeSelected(value)
                }
                CheckBox {
                    Layout.columnSpan: 2
                    text: "全部静音"
                    checked: menu.muted
                    onToggled: menu.mutedSelected(checked)
                }
                Label {
                    Layout.columnSpan: 2
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "当前版本暂无音频素材，这些控件仅保留媒体配置，暂不会播放声音。"
                    color: "#aeb8b2"
                }
            }
        }
    }

    ColumnLayout {
        visible: menu.historyVisible
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 760)
        spacing: 12

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: "历史战绩 Top 3"
            color: "white"
            font.pixelSize: 28
        }

        Label {
            visible: menu.historyRecords.length === 0
            Layout.alignment: Qt.AlignHCenter
            text: "暂无通关记录"
            color: "#d7ddd9"
            font.pixelSize: 18
        }

        Repeater {
            model: menu.historyRecords
            delegate: GroupBox {
                required property int index
                required property var modelData
                Layout.fillWidth: true
                title: "第 " + (index + 1) + " 名"
                GridLayout {
                    anchors.fill: parent
                    columns: 4
                    columnSpacing: 18
                    Label { text: "完成时间：" + modelData.completedAt; color: "#d7ddd9" }
                    Label { text: "经验倍率：" + Number(modelData.experienceMultiplier).toFixed(1) + "倍"; color: "#d7ddd9" }
                    Label { text: "最终得分：" + modelData.score; color: "#d7ddd9" }
                    Label { text: "通关用时：" + menu.formatDuration(modelData.clearTimeMs); color: "#d7ddd9" }
                }
            }
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            Layout.preferredWidth: 160
            Layout.preferredHeight: 48
            text: "返回主菜单"
            onClicked: menu.historyBackRequested()
        }
    }
}
