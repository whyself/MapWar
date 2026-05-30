import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    property int tileSize: 32
    property int columns: Math.ceil(width / tileSize) + 2
    property int rows: Math.ceil(height / tileSize) + 2
    property var tiles: []
    property var units: []

    function refresh() {
        tiles = gameController.visibleTiles(columns, rows)
        units = gameController.visibleUnits()
        mapCanvas.requestPaint()
    }

    Component.onCompleted: {
        refresh()
        inputLayer.forceActiveFocus()
    }

    Connections {
        target: gameController

        function onStateChanged() {
            refresh()
        }
    }

    Timer {
        interval: 33
        running: true
        repeat: true
        onTriggered: gameController.update(interval)
    }

    Rectangle {
        anchors.fill: parent
        color: "#101512"

        Item {
            id: inputLayer
            anchors.fill: parent
            focus: true

            Keys.onPressed: event => {
                if (event.key === Qt.Key_Up || event.key === Qt.Key_W) {
                    gameController.moveUp()
                    event.accepted = true
                } else if (event.key === Qt.Key_Down || event.key === Qt.Key_S) {
                    gameController.moveDown()
                    event.accepted = true
                } else if (event.key === Qt.Key_Left || event.key === Qt.Key_A) {
                    gameController.moveLeft()
                    event.accepted = true
                } else if (event.key === Qt.Key_Right || event.key === Qt.Key_D) {
                    gameController.moveRight()
                    event.accepted = true
                }
            }
        }

        Canvas {
            id: mapCanvas
            anchors.fill: parent

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()

                for (let i = 0; i < root.tiles.length; ++i) {
                    const tile = root.tiles[i]
                    const x = tile.screenX * root.tileSize
                    const y = tile.screenY * root.tileSize

                    ctx.fillStyle = tile.type === "floor" ? "#4f8f46" : "#686d70"
                    ctx.fillRect(x, y, root.tileSize, root.tileSize)
                    ctx.strokeStyle = "rgba(0, 0, 0, 0.18)"
                    ctx.strokeRect(x, y, root.tileSize, root.tileSize)
                }

                const centerX = Math.floor(root.columns / 2)
                const centerY = Math.floor(root.rows / 2)

                for (let j = 0; j < root.units.length; ++j) {
                    const unit = root.units[j]
                    const unitX = (centerX + unit.x) * root.tileSize
                    const unitY = (centerY + unit.y) * root.tileSize

                    ctx.fillStyle = unit.type === "player" ? "#2f80ed" : "#d64545"
                    ctx.fillRect(unitX + 4, unitY + 4, root.tileSize - 8, root.tileSize - 8)
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 12
            width: 280
            height: 88
            color: "#19211d"
            border.color: "#33443b"
            radius: 6

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    color: "white"
                    font.pixelSize: 18
                    text: "HP " + gameController.playerHp + " / " + gameController.playerMaxHp
                }

                Text {
                    color: "#d8e8d2"
                    font.pixelSize: 16
                    text: "Tokens " + gameController.playerTokens
                }

                Text {
                    color: "#9eb4a8"
                    font.pixelSize: 13
                    text: "Camera " + gameController.cameraX + ", " + gameController.cameraY
                }
            }
        }
    }
}
