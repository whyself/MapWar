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
    property var renderedUnits: []
    property real renderCameraX: gameController.cameraX
    property real renderCameraY: gameController.cameraY
    property real targetCameraX: gameController.cameraX
    property real targetCameraY: gameController.cameraY

    Behavior on renderCameraX {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    Behavior on renderCameraY {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    function refresh() {
        targetCameraX = gameController.cameraX
        targetCameraY = gameController.cameraY
        renderCameraX = targetCameraX
        renderCameraY = targetCameraY

        tiles = gameController.visibleTiles(columns + 2, rows + 2)
        const nextUnits = gameController.visibleUnits()
        const previousById = ({})

        for (let i = 0; i < renderedUnits.length; ++i) {
            const rendered = renderedUnits[i]
            previousById[rendered.id] = rendered
        }

        const updatedUnits = []
        for (let j = 0; j < nextUnits.length; ++j) {
            const unit = nextUnits[j]
            const previous = previousById[unit.id]
            const displayX = previous ? previous.displayX : unit.worldX
            const displayY = previous ? previous.displayY : unit.worldY
            updatedUnits.push({
                id: unit.id,
                type: unit.type,
                worldX: unit.worldX,
                worldY: unit.worldY,
                displayX: displayX,
                displayY: displayY
            })
        }
        renderedUnits = updatedUnits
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
        onTriggered: {
            gameController.update(interval)

            let changed = false
            for (let i = 0; i < renderedUnits.length; ++i) {
                const unit = renderedUnits[i]
                const nextX = unit.displayX + (unit.worldX - unit.displayX) * 0.28
                const nextY = unit.displayY + (unit.worldY - unit.displayY) * 0.28
                if (Math.abs(nextX - unit.displayX) > 0.001 || Math.abs(nextY - unit.displayY) > 0.001) {
                    unit.displayX = nextX
                    unit.displayY = nextY
                    changed = true
                }
            }
            if (changed) {
                renderedUnits = renderedUnits
                mapCanvas.requestPaint()
            }
        }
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

                const viewStartX = root.renderCameraX - root.columns / 2
                const viewStartY = root.renderCameraY - root.rows / 2

                for (let i = 0; i < root.tiles.length; ++i) {
                    const tile = root.tiles[i]
                    const x = (tile.worldX - viewStartX) * root.tileSize
                    const y = (tile.worldY - viewStartY) * root.tileSize

                    ctx.fillStyle = tile.type === "floor" ? "#4f8f46" : "#686d70"
                    ctx.fillRect(x, y, root.tileSize, root.tileSize)
                    ctx.strokeStyle = "rgba(0, 0, 0, 0.18)"
                    ctx.strokeRect(x, y, root.tileSize, root.tileSize)
                }

                for (let j = 0; j < root.renderedUnits.length; ++j) {
                    const unit = root.renderedUnits[j]
                    const unitX = (unit.displayX - viewStartX) * root.tileSize
                    const unitY = (unit.displayY - viewStartY) * root.tileSize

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
