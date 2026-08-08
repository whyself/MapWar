import QtQuick
import QtQuick.Controls

Rectangle {
    id: overlay
    required property var cards
    signal cardChosen(int optionId)
    signal skipChosen()

    color: Qt.rgba(0, 0, 0, 0.58)

    Column {
        anchors.centerIn: parent
        spacing: 18
        Row {
            spacing: 24
            Repeater {
                model: overlay.cards
                Rectangle {
                    width: 260
                    height: 176
                    radius: 6
                    opacity: modelData.selectable ? 1.0 : 0.58
                    color: "#1d271f"
                    border.color: modelData.selectable ? "#8fd694" : "#777777"
                    Column {
                        anchors.fill: parent
                        anchors.margins: 16
                        spacing: 10
                        Text { color: "#dfffe2"; font.pixelSize: 16; text: (index + 1) + ". " + modelData.title }
                        Text {
                            width: parent.width
                            color: "#c6d6c8"
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                            text: modelData.description
                        }
                        Button {
                            width: parent.width
                            enabled: modelData.selectable
                            text: modelData.selectable ? "选择" : "未解锁原技能"
                            onClicked: overlay.cardChosen(modelData.id)
                        }
                    }
                }
            }
        }
        Button {
            anchors.horizontalCenter: parent.horizontalCenter
            visible: overlay.cards.length > 0 && overlay.cards[0].isEvolution
            text: "跳过本次进化"
            onClicked: overlay.skipChosen()
        }
    }
}
