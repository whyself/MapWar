import QtQuick

Item {
    id: action
    required property string label
    property bool chosen: false
    property bool primary: false
    property bool compact: false
    readonly property bool lit: chosen || mouse.containsMouse
    signal clicked
    signal hovered
    width: 300
    height: compact ? 42 : 54
    scale: mouse.pressed ? .96 : 1
    Behavior on scale {
        NumberAnimation {
            duration: 100
        }
    }
    Rectangle {
        anchors.fill: parent
        color: action.primary ? (action.lit ? "#d9452a" : "#b73623") : action.lit ? "#324443" : "#85102229"
        border.color: action.lit ? "#ffe0a4" : "#608dab9f"
        Behavior on color {
            ColorAnimation {
                duration: 140
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: 4
            color: "transparent"
            border.color: "#60efd29a"
            visible: action.primary
        }
    }
    Text {
        anchors.centerIn: parent
        color: action.lit || action.primary ? "#fff5da" : "#deebe4"
        font.family: "Microsoft YaHei"
        font.letterSpacing: action.compact ? 1 : 4
        font.pixelSize: action.compact ? 16 : 21
        font.bold: action.primary
        text: action.label
    }
    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onEntered: {
            action.hovered();
            audio.cue("hover");
        }
        onClicked: {
            audio.cue("choose");
            action.clicked();
        }
    }
}
