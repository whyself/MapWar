import QtQuick

Item {
    id: menu
    required property var game
    readonly property int page: game.page === "menu" ? 0 : 1
    property int cursor: 0
    property bool keyboard: true
    HoverHandler {
        enabled: menu.visible && menu.page === 0
        onPointChanged: if (point.position.x > 0 && point.position.y > 0 && !hoverLock.running)
            menu.keyboard = false
    }
    Timer {
        id: hoverLock
        interval: 160
    }
    readonly property var entries: ["踏入裂境", "操作指南", "声音与画面", "裂境战绩", "退出游戏"]
    readonly property var prefs: game.options
    readonly property real inset: Math.max(68, width * .073)
    property real breeze: 0
    function activate(i) {
        game.navigate(i);
    }
    function handle(k) {
        keyboard = true;
        hoverLock.restart();
        if (k === Qt.Key_Up || k === Qt.Key_W || k === Qt.Key_Down || k === Qt.Key_S) {
            cursor = (cursor + ((k === Qt.Key_W || k === Qt.Key_Up) ? entries.length - 1 : 1)) % entries.length;
            audio.cue("hover");
        }
        if (k === Qt.Key_Return || k === Qt.Key_Enter || k === Qt.Key_Space)
            activate(cursor);
    }
    Image {
        anchors.fill: parent
        source: "../assets/eclipse/moon.png"
        fillMode: Image.PreserveAspectCrop
        horizontalAlignment: Image.AlignHCenter
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop {
                position: 0
                color: menu.page ? "#f2031822" : "#3a031922"
            }
            GradientStop {
                position: .43
                color: menu.page ? "#ec031822" : "#00031822"
            }
            GradientStop {
                position: .66
                color: "#00031822"
            }
        }
    }
    NumberAnimation on breeze {
        from: 0
        to: 1
        duration: 19000
        loops: Animation.Infinite
        running: menu.visible && !menu.prefs.steady
    }
    Repeater {
        model: menu.visible ? 45 : 0
        delegate: Item {
            required property int index
            readonly property real f: (index * .618 + menu.breeze * (index % 3 + 1)) % 1
            x: menu.width * ((index * .389 + .7 - f * .31 + 1) % 1) + Math.sin(f * 16) * 28
            y: menu.height * f
            rotation: f * 550 + index * 21
            opacity: Math.sin(f * Math.PI) * .75
            width: index % 4 === 0 ? 16 : 4
            height: width * .50
            Rectangle {
                anchors.fill: parent
                radius: height * .45
                color: parent.index % 4 === 0 ? "#ff542a" : "#ffcb75"
            }
            Rectangle {
                anchors.centerIn: parent
                visible: parent.index % 4 === 0
                width: parent.width * .44
                height: parent.height * 1.7
                radius: 3
                color: "#de3d27"
                rotation: 23
            }
        }
    }
    Item {
        visible: menu.page === 0
        x: menu.inset
        y: parent.height / 2 - 320
        width: 480
        height: 640
        Image {
            x: -29
            y: 20
            width: 477
            height: 159
            mipmap: true
            source: "../assets/eclipse/title.png"
        }
        Rectangle {
            x: 449
            y: 108
            width: 29
            height: 50
            color: "#bc3222"
            rotation: 5
            radius: 2
            Text {
                anchors.centerIn: parent
                text: "裂\n境"
                font.family: "KaiTi"
                font.pixelSize: 20
                color: "#fff0cd"
            }
        }
        Row {
            x: 15
            y: 193
            spacing: 16
            Rectangle {
                width: 42
                height: 1
                y: 9
                color: "#cda96c"
            }
            Text {
                text: "MAPWAR   /   RIFT   III"
                font.family: "Georgia"
                font.letterSpacing: 4
                font.pixelSize: 14
                color: "#e7c28a"
            }
            Rectangle {
                width: 42
                height: 1
                y: 9
                color: "#cda96c"
            }
        }
        Column {
            x: 4
            y: 254
            spacing: 9
            Repeater {
                model: menu.entries
                delegate: Item {
                    id: entry
                    required property int index
                    required property string modelData
                    readonly property bool chosen: menu.cursor === index
                    width: 345
                    height: 52
                    x: chosen ? 6 : 0
                    Behavior on x {
                        NumberAnimation {
                            duration: 170
                            easing.type: Easing.OutCubic
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        opacity: entry.chosen ? 1 : 0
                        Behavior on opacity {
                            NumberAnimation {
                                duration: 140
                            }
                        }
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop {
                                position: 0
                                color: "#9e2e20"
                            }
                            GradientStop {
                                position: .4
                                color: "#cc3822"
                            }
                            GradientStop {
                                position: 1
                                color: "#00ba3221"
                            }
                        }
                        Rectangle {
                            width: 212
                            height: 1
                            color: "#de9259"
                        }
                        Rectangle {
                            width: 212
                            height: 1
                            y: 51
                            color: "#de9259"
                        }
                    }
                    Rectangle {
                        x: 20
                        anchors.verticalCenter: parent.verticalCenter
                        width: entry.chosen ? 12 : 7
                        height: width
                        rotation: 45
                        color: "transparent"
                        border.color: entry.chosen ? "#fff4cf" : "#ac9060"
                        Rectangle {
                            visible: entry.chosen
                            anchors.centerIn: parent
                            width: 6
                            height: 6
                            color: "#ffedb9"
                        }
                    }
                    Text {
                        x: 58
                        anchors.verticalCenter: parent.verticalCenter
                        text: entry.modelData
                        color: entry.chosen ? "#fff5cf" : "#deece9"
                        font.pixelSize: entry.chosen ? 28 : 24
                        font.family: "KaiTi"
                        font.bold: true
                        font.letterSpacing: 5
                    }
                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onPositionChanged: if (!menu.keyboard && menu.cursor !== entry.index) {
                            menu.cursor = entry.index;
                            audio.cue("hover");
                        }
                        onClicked: {
                            menu.cursor = entry.index;
                            audio.cue("choose");
                            menu.activate(entry.index);
                        }
                    }
                }
            }
        }
        Text {
            x: 16
            y: 616
            text: "↑ ↓   选择       Enter   确认       F11   全屏"
            color: "#9eb8ba"
            font.pixelSize: 15
            font.family: "Microsoft YaHei"
        }
    }
}
