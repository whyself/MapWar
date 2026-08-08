import QtQuick

Rectangle {
    id: bar
    required property var boss
    visible: boss && boss.id !== undefined
    width: 420
    height: 34
    radius: 5
    color: "#241615"
    border.color: "#8d3f38"
    Text {
        anchors.centerIn: parent
        color: "#ffe4df"
        text: bar.visible ? (bar.boss.name + "  " + bar.boss.hp + " / " + bar.boss.maxHp) : ""
    }
}
