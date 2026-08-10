// 开局设置界面：配置经验/伤害倍率、开局抽卡次数、音量并开始新游戏。
//
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: menu

    required property real experienceMultiplier
    required property real damageMultiplier
    required property int openingDrawCount
    required property real musicVolume
    required property real effectsVolume
    required property bool muted
    required property var historyRecords

    property string page: "main"
    readonly property string uiFontFamily: bundledUiFont.status === FontLoader.Ready
        && bundledUiFont.name.length > 0 ? bundledUiFont.name
        : (Qt.platform.os === "windows" ? "Microsoft YaHei UI" : "Noto Sans CJK SC")
    readonly property color textPrimary: "#EAF4FA"
    readonly property color textSecondary: "#A9C1CF"
    readonly property color accent: "#5FE5FF"
    readonly property color accentDeep: "#718CF4"

    signal startRequested()
    signal exitRequested()
    signal experienceMultiplierSelected(real value)
    signal damageMultiplierSelected(real value)
    signal openingDrawCountSelected(int value)
    signal musicVolumeSelected(real value)
    signal effectsVolumeSelected(real value)
    signal mutedSelected(bool value)

    FontLoader {
        id: bundledUiFont
        source: "../assets/fonts/NotoSansSC-VF.ttf"
    }

    color: "#07111D"

    Image {
        anchors.fill: parent
        source: "../assets/menu/start-menu-poster-ice-sea-soda-v1.png"
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        mipmap: true
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.rgba(2 / 255, 8 / 255, 15 / 255, 0.24)
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 132
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.78) }
            GradientStop { position: 1.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.0) }
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 150
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.0) }
            GradientStop { position: 1.0; color: Qt.rgba(3 / 255, 10 / 255, 18 / 255, 0.72) }
        }
    }

    onVisibleChanged: {
        if (visible) page = "main"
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

    component FrostText: MetalText {
        color: menu.textPrimary
        font.family: menu.uiFontFamily
        outlineColor: "#07111D"
    }

    component ClearText: Text {
        color: menu.textPrimary
        font.family: menu.uiFontFamily
        renderType: Text.NativeRendering
    }

    Item {
        id: uiCanvas
        width: 960
        height: 640
        anchors.centerIn: parent
        transformOrigin: Item.Center
        scale: Math.min(menu.width / width, menu.height / height)

    Item {
        visible: menu.page === "main"
        anchors.fill: parent

        Image {
            id: mainTitle
            anchors.top: parent.top
            anchors.topMargin: 10
            anchors.horizontalCenter: parent.horizontalCenter
            width: 580
            height: 136
            source: "../assets/menu/menu-title-metallic-silver-v1.png"
            fillMode: Image.PreserveAspectFit
            smooth: true
            mipmap: true
        }

        FrostText {
            id: mainSubtitle
            anchors.top: mainTitle.bottom
            anchors.topMargin: -7
            anchors.horizontalCenter: mainTitle.horizontalCenter
            text: "冰海行动终端  ·  击败 100 级最终 Boss 完成清剿"
            color: "#BDEFFF"
            font.pixelSize: 13
            font.letterSpacing: 0.6
        }

        ColumnLayout {
            id: mainActions
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: mainSubtitle.bottom
            anchors.topMargin: 10
            width: 310
            height: 350
            spacing: 7

            FrostGroupBox {
                title: "行动简报"
                fontFamily: menu.uiFontFamily
                Layout.fillWidth: true
                Layout.minimumHeight: 149
                Layout.preferredHeight: 149
                Layout.maximumHeight: 149

                ColumnLayout {
                    anchors.fill: parent
                    spacing: 9

                    ClearText {
                        Layout.fillWidth: true
                        text: "经验倍率  " + menu.experienceMultiplier.toFixed(1)
                            + "×    ·    开局  " + menu.openingDrawCount + " 抽"
                        color: menu.textSecondary
                        font.pixelSize: 13
                    }

                    FrostMenuButton {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        primary: true
                        text: "开始作战"
                        labelSource: "../assets/menu/labels/menu-label-start-v1.png"
                        labelScale: 1.22
                        trailingText: "ENTER"
                        fontFamily: menu.uiFontFamily
                        onClicked: menu.startRequested()
                    }
                }
            }

            FrostMenuButton {
                Layout.fillWidth: true
                Layout.minimumHeight: 60
                Layout.preferredHeight: 60
                Layout.maximumHeight: 60
                text: "难度设置"
                labelSource: "../assets/menu/labels/menu-label-difficulty-v1.png"
                trailingText: "›"
                fontFamily: menu.uiFontFamily
                onClicked: menu.page = "difficulty"
            }

            FrostMenuButton {
                Layout.fillWidth: true
                Layout.minimumHeight: 60
                Layout.preferredHeight: 60
                Layout.maximumHeight: 60
                text: "媒体设置"
                labelSource: "../assets/menu/labels/menu-label-media-v1.png"
                trailingText: "›"
                fontFamily: menu.uiFontFamily
                onClicked: menu.page = "media"
            }

            FrostMenuButton {
                Layout.fillWidth: true
                Layout.minimumHeight: 60
                Layout.preferredHeight: 60
                Layout.maximumHeight: 60
                text: "退出游戏"
                labelSource: "../assets/menu/labels/menu-label-exit-v1.png"
                fontFamily: menu.uiFontFamily
                onClicked: menu.exitRequested()
            }
        }

        FrostGroupBox {
            anchors.left: mainActions.right
            anchors.leftMargin: 22
            anchors.top: mainActions.top
            width: Math.min(276, parent.width - x - 18)
            height: mainActions.height
            title: "战绩 Top 3"
            fontFamily: menu.uiFontFamily

            ColumnLayout {
                anchors.fill: parent
                spacing: 7

                ClearText {
                    visible: menu.historyRecords.length === 0
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 34
                    text: "暂无通关记录"
                    color: menu.textSecondary
                    font.pixelSize: 14
                }

                Repeater {
                    model: menu.historyRecords

                    delegate: Rectangle {
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 70
                        radius: 7
                        color: index === 0
                            ? Qt.rgba(20 / 255, 63 / 255, 82 / 255, 0.90)
                            : Qt.rgba(9 / 255, 28 / 255, 42 / 255, 0.84)
                        border.width: 1
                        border.color: index === 0 ? menu.accent : "#29495D"

                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: 3
                            radius: parent.radius
                            color: index === 0 ? menu.accent : menu.accentDeep
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 11
                            anchors.rightMargin: 10
                            anchors.topMargin: 7
                            anchors.bottomMargin: 7
                            spacing: 8

                            ClearText {
                                Layout.preferredWidth: 31
                                text: "#" + (index + 1)
                                color: index === 0 ? menu.accent : "#C5D7E1"
                                font.pixelSize: 17
                                font.bold: true
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 5
                                    ClearText {
                                        text: "得分 " + modelData.score
                                        color: "#EAF4FA"
                                        font.pixelSize: 14
                                        font.weight: Font.DemiBold
                                    }
                                    Item { Layout.fillWidth: true }
                                    ClearText {
                                        text: Number(modelData.experienceMultiplier).toFixed(1) + "×"
                                        color: menu.accent
                                        font.pixelSize: 12
                                        font.weight: Font.DemiBold
                                    }
                                }
                                ClearText {
                                    text: "用时 " + menu.formatDuration(modelData.clearTimeMs)
                                    color: menu.textSecondary
                                    font.pixelSize: 12
                                }
                                ClearText {
                                    text: modelData.completedAt
                                    color: "#6F8B9B"
                                    font.pixelSize: 10
                                }
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    ColumnLayout {
        visible: menu.page === "records"
        anchors.centerIn: parent
        width: Math.min(parent.width - 80, 620)
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            FrostMenuButton {
                compact: true
                leadingText: "‹"
                Layout.minimumWidth: 112
                Layout.preferredWidth: 112
                Layout.maximumWidth: 112
                Layout.minimumHeight: 44
                Layout.preferredHeight: 44
                Layout.maximumHeight: 44
                text: "返回"
                labelSource: "../assets/menu/labels/menu-label-back-v1.png"
                fontFamily: menu.uiFontFamily
                onClicked: menu.page = "main"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                ClearText {
                    text: "COMBAT RECORDS"
                    color: menu.accent
                    font.pixelSize: 12
                    font.letterSpacing: 2
                }
                FrostText {
                    text: "得分排行榜 Top 3"
                    font.pixelSize: 27
                    font.bold: true
                }
            }
        }

        FrostGroupBox {
            title: "最近完成的冰海清剿记录"
            fontFamily: menu.uiFontFamily
            Layout.fillWidth: true
            Layout.preferredHeight: 300

            ColumnLayout {
                anchors.fill: parent
                spacing: 9

                ClearText {
                    visible: menu.historyRecords.length === 0
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 42
                    text: "暂无通关记录"
                    color: menu.textSecondary
                    font.pixelSize: 16
                }

                Repeater {
                    model: menu.historyRecords

                    delegate: Rectangle {
                        required property int index
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredHeight: 72
                        radius: 7
                        color: index === 0
                            ? Qt.rgba(20 / 255, 63 / 255, 82 / 255, 0.90)
                            : Qt.rgba(9 / 255, 28 / 255, 42 / 255, 0.84)
                        border.width: 1
                        border.color: index === 0 ? menu.accent : "#29495D"

                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: 4
                            radius: parent.radius
                            color: index === 0 ? menu.accent : menu.accentDeep
                        }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 16
                            anchors.rightMargin: 16
                            anchors.topMargin: 9
                            anchors.bottomMargin: 9
                            spacing: 14

                            ClearText {
                                Layout.preferredWidth: 44
                                text: "#" + (index + 1)
                                color: index === 0 ? menu.accent : "#C5D7E1"
                                font.pixelSize: 19
                                font.bold: true
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ClearText {
                                        text: "得分  " + modelData.score
                                        color: "#EAF4FA"
                                        font.pixelSize: 16
                                        font.weight: Font.DemiBold
                                    }
                                    Item { Layout.fillWidth: true }
                                    ClearText {
                                        text: Number(modelData.experienceMultiplier).toFixed(1) + "× 经验"
                                        color: menu.accent
                                        font.pixelSize: 13
                                        font.weight: Font.DemiBold
                                    }
                                }
                                ClearText {
                                    text: "用时  " + menu.formatDuration(modelData.clearTimeMs)
                                    color: menu.textSecondary
                                    font.pixelSize: 13
                                }
                                ClearText {
                                    text: modelData.completedAt
                                    color: "#6F8B9B"
                                    font.pixelSize: 11
                                }
                            }
                        }
                    }
                }

                Item { Layout.fillHeight: true }
            }
        }
    }

    ColumnLayout {
        visible: menu.page === "difficulty"
        anchors.centerIn: parent
        width: Math.min(parent.width - 64, 680)
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            FrostMenuButton {
                compact: true
                leadingText: "‹"
                Layout.minimumWidth: 112
                Layout.preferredWidth: 112
                Layout.maximumWidth: 112
                Layout.minimumHeight: 44
                Layout.preferredHeight: 44
                Layout.maximumHeight: 44
                text: "返回"
                labelSource: "../assets/menu/labels/menu-label-back-v1.png"
                fontFamily: menu.uiFontFamily
                onClicked: menu.page = "main"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                FrostText {
                    text: "DIFFICULTY"
                    color: menu.accent
                    font.pixelSize: 12
                    font.letterSpacing: 2
                }
                FrostText {
                    text: "难度设置"
                    font.pixelSize: 28
                    font.bold: true
                }
            }
        }

        FrostGroupBox {
            title: "经验倍率"
            fontFamily: menu.uiFontFamily
            Layout.fillWidth: true
            Layout.preferredHeight: 176

            ColumnLayout {
                anchors.fill: parent
                spacing: 9

                FrostText {
                    text: "经验获取倍率：" + menu.experienceMultiplier.toFixed(1) + " 倍"
                    font.pixelSize: 17
                }

                FrostSlider {
                    Layout.fillWidth: true
                    from: 0.1
                    to: 10.0
                    stepSize: 0.1
                    value: menu.experienceMultiplier
                    onMoved: menu.experienceMultiplierSelected(value)
                }

                RowLayout {
                    Layout.fillWidth: true
                    FrostText { text: "0.1×"; color: "#7895A6"; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    FrostText { text: "1.0× 标准"; color: menu.textSecondary; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    FrostText { text: "10.0×"; color: "#7895A6"; font.pixelSize: 12 }
                }

                FrostText {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "倍率只影响经验获取速度；倍率越高，升级以及 50 / 100 级 Boss 出现得越快。"
                    color: menu.textSecondary
                    font.pixelSize: 13
                }
            }
        }

        FrostGroupBox {
            title: "伤害倍率"
            fontFamily: menu.uiFontFamily
            Layout.fillWidth: true
            Layout.minimumHeight: 188
            Layout.preferredHeight: 188
            Layout.maximumHeight: 188

            ColumnLayout {
                anchors.fill: parent
                spacing: 8

                FrostText {
                    text: "玩家造成伤害倍率：" + menu.damageMultiplier.toFixed(1) + " 倍"
                    font.pixelSize: 17
                }

                FrostSlider {
                    Layout.fillWidth: true
                    from: 0.1
                    to: 5.0
                    stepSize: 0.1
                    value: menu.damageMultiplier
                    onMoved: menu.damageMultiplierSelected(value)
                }

                RowLayout {
                    Layout.fillWidth: true
                    FrostText { text: "0.1×"; color: "#7895A6"; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    FrostText { text: "1.0× 标准"; color: menu.textSecondary; font.pixelSize: 12 }
                    Item { Layout.fillWidth: true }
                    FrostText { text: "5.0×"; color: "#7895A6"; font.pixelSize: 12 }
                }

                FrostText {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 30
                    wrapMode: Text.WordWrap
                    text: "只影响玩家本体对敌人和 Boss 造成的伤害。"
                    color: menu.textSecondary
                    font.pixelSize: 12
                }
            }
        }

        FrostGroupBox {
            title: "开局抽卡"
            fontFamily: menu.uiFontFamily
            Layout.fillWidth: true
            Layout.preferredHeight: 158

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true

                    FrostText {
                        Layout.fillWidth: true
                        text: "开局连抽次数"
                        font.pixelSize: 17
                    }

                    SpinBox {
                        from: 0
                        to: 10
                        stepSize: 1
                        editable: false
                        value: menu.openingDrawCount
                        font.family: menu.uiFontFamily
                        font.pixelSize: 16
                        palette.base: "#0D1E2D"
                        palette.text: menu.textPrimary
                        palette.button: "#143247"
                        palette.buttonText: menu.textPrimary
                        palette.highlight: menu.accentDeep
                        onValueModified: menu.openingDrawCountSelected(value)
                    }
                }

                FrostText {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: menu.openingDrawCount === 0
                        ? "0 次：开局不抽卡，直接开始战斗。"
                        : ("开局连续进行 " + menu.openingDrawCount
                           + " 次普通三选一；每选一张进入下一抽，不会出现进化卡。")
                    color: menu.textSecondary
                    font.pixelSize: 13
                }
            }
        }
    }

    ColumnLayout {
        visible: menu.page === "media"
        anchors.centerIn: parent
        width: Math.min(parent.width - 64, 680)
        spacing: 14

        RowLayout {
            Layout.fillWidth: true
            spacing: 14

            FrostMenuButton {
                compact: true
                leadingText: "‹"
                Layout.minimumWidth: 112
                Layout.preferredWidth: 112
                Layout.maximumWidth: 112
                Layout.minimumHeight: 44
                Layout.preferredHeight: 44
                Layout.maximumHeight: 44
                text: "返回"
                labelSource: "../assets/menu/labels/menu-label-back-v1.png"
                fontFamily: menu.uiFontFamily
                onClicked: menu.page = "main"
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0
                FrostText {
                    text: "MEDIA"
                    color: menu.accent
                    font.pixelSize: 12
                    font.letterSpacing: 2
                }
                FrostText {
                    text: "媒体设置"
                    font.pixelSize: 28
                    font.bold: true
                }
            }
        }

        FrostGroupBox {
            title: "声音"
            fontFamily: menu.uiFontFamily
            Layout.fillWidth: true
            Layout.preferredHeight: 220

            GridLayout {
                anchors.fill: parent
                columns: 2
                columnSpacing: 16
                rowSpacing: 12

                FrostText { text: "背景音乐音量"; font.pixelSize: 14 }
                FrostSlider {
                    Layout.fillWidth: true
                    from: 0
                    to: 1
                    stepSize: 0.05
                    value: menu.musicVolume
                    enabled: !menu.muted
                    onMoved: menu.musicVolumeSelected(value)
                }

                FrostText { text: "游戏音效音量"; font.pixelSize: 14 }
                FrostSlider {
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
                    font.family: menu.uiFontFamily
                    font.pixelSize: 14
                    palette.windowText: menu.textPrimary
                    palette.highlight: menu.accentDeep
                    onToggled: menu.mutedSelected(checked)
                }

                FrostText {
                    Layout.columnSpan: 2
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: "当前版本暂无音频素材，这些选项先作为媒体配置保留。"
                    color: menu.textSecondary
                    font.pixelSize: 13
                }
            }
        }
    }

    }
}
