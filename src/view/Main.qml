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
    property int tileCameraX: 2147483647
    property int tileCameraY: 2147483647
    property int lastTileColumns: 0
    property int lastTileRows: 0
    property int lastCombatSequence: 0
    property int lastDashSequence: 0
    property string lastPressedDirection: ""
    property double lastPressedAt: 0
    property var attackOffsets: ({})
    property var hitEffects: ({})
    property var dashEffects: ({})
    property real renderCameraX: gameController.cameraX
    property real renderCameraY: gameController.cameraY

    function refresh() {
        refreshTilesIfNeeded()
        refreshUnits()
        syncCameraToRenderedPlayer()
        processCombatEvent()
        processDashEvent()
        mapCanvas.requestPaint()
    }

    function refreshTilesIfNeeded() {
        if (tileCameraX === gameController.cameraX
                && tileCameraY === gameController.cameraY
                && lastTileColumns === columns
                && lastTileRows === rows) {
            return
        }

        tileCameraX = gameController.cameraX
        tileCameraY = gameController.cameraY
        lastTileColumns = columns
        lastTileRows = rows
        tiles = gameController.visibleTiles(columns + 4, rows + 4)
    }

    function refreshUnits() {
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
    }

    function renderedPlayer() {
        for (let i = 0; i < renderedUnits.length; ++i) {
            if (renderedUnits[i].type === "player") {
                return renderedUnits[i]
            }
        }
        return null
    }

    function syncCameraToRenderedPlayer() {
        const player = renderedPlayer()
        if (!player) {
            return false
        }

        if (Math.abs(player.displayX - root.renderCameraX) <= 0.001
                && Math.abs(player.displayY - root.renderCameraY) <= 0.001) {
            return false
        }

        root.renderCameraX = player.displayX
        root.renderCameraY = player.displayY
        return true
    }

    function processCombatEvent() {
        const event = gameController.lastCombatEvent()
        if (!event.sequence || event.sequence === lastCombatSequence) {
            return
        }

        lastCombatSequence = event.sequence
        const vector = directionVector(event.direction)
        attackOffsets[event.attackerId] = {
            x: vector.x * 0.22,
            y: vector.y * 0.22,
            ttl: 120
        }
        hitEffects[event.targetId] = {
            ttl: 120
        }
    }

    function processDashEvent() {
        const event = gameController.lastDashEvent()
        if (!event.sequence || event.sequence === lastDashSequence) {
            return
        }

        lastDashSequence = event.sequence
        dashEffects[event.unitId] = {
            fromX: event.startWorldX,
            fromY: event.startWorldY,
            toX: event.endWorldX,
            toY: event.endWorldY,
            ttl: 150
        }
    }

    function directionVector(direction) {
        if (direction === "up") {
            return { x: 0, y: -1 }
        }
        if (direction === "down") {
            return { x: 0, y: 1 }
        }
        if (direction === "left") {
            return { x: -1, y: 0 }
        }
        return { x: 1, y: 0 }
    }

    Component.onCompleted: {
        refresh()
        inputLayer.forceActiveFocus()
    }

    Timer {
        interval: 33
        running: true
        repeat: true
        onTriggered: {
            gameController.update(interval)
            refreshTilesIfNeeded()
            refreshUnits()
            processCombatEvent()
            processDashEvent()

            let changed = false
            for (let i = 0; i < renderedUnits.length; ++i) {
                const unit = renderedUnits[i]
                const nextX = unit.displayX + (unit.worldX - unit.displayX) * 0.42
                const nextY = unit.displayY + (unit.worldY - unit.displayY) * 0.42
                if (Math.abs(nextX - unit.displayX) > 0.001 || Math.abs(nextY - unit.displayY) > 0.001) {
                    unit.displayX = nextX
                    unit.displayY = nextY
                    changed = true
                }
            }

            changed = syncCameraToRenderedPlayer() || changed

            for (const attackerId in attackOffsets) {
                attackOffsets[attackerId].ttl -= interval
                if (attackOffsets[attackerId].ttl <= 0) {
                    delete attackOffsets[attackerId]
                }
                changed = true
            }

            for (const targetId in hitEffects) {
                hitEffects[targetId].ttl -= interval
                if (hitEffects[targetId].ttl <= 0) {
                    delete hitEffects[targetId]
                }
                changed = true
            }

            for (const unitId in dashEffects) {
                dashEffects[unitId].ttl -= interval
                if (dashEffects[unitId].ttl <= 0) {
                    delete dashEffects[unitId]
                }
                changed = true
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
                    handleDirection("up")
                    event.accepted = true
                } else if (event.key === Qt.Key_Down || event.key === Qt.Key_S) {
                    handleDirection("down")
                    event.accepted = true
                } else if (event.key === Qt.Key_Left || event.key === Qt.Key_A) {
                    handleDirection("left")
                    event.accepted = true
                } else if (event.key === Qt.Key_Right || event.key === Qt.Key_D) {
                    handleDirection("right")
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
                    const attack = root.attackOffsets[unit.id]
                    const hit = root.hitEffects[unit.id]
                    const dash = root.dashEffects[unit.id]
                    const attackProgress = attack ? Math.max(0, attack.ttl / 120) : 0
                    const leanX = attack ? attack.x * Math.sin(attackProgress * Math.PI) : 0
                    const leanY = attack ? attack.y * Math.sin(attackProgress * Math.PI) : 0
                    let displayX = unit.displayX
                    let displayY = unit.displayY
                    if (dash) {
                        const progress = 1 - Math.max(0, dash.ttl / 150)
                        const eased = 1 - Math.pow(1 - progress, 3)
                        displayX = dash.fromX + (dash.toX - dash.fromX) * eased
                        displayY = dash.fromY + (dash.toY - dash.fromY) * eased
                    }
                    const unitX = (displayX + leanX - viewStartX) * root.tileSize
                    const unitY = (displayY + leanY - viewStartY) * root.tileSize
                    const horizontalLean = Math.abs(leanX) > Math.abs(leanY)
                    const stretch = attack ? Math.sin(attackProgress * Math.PI) * 4 : 0
                    const inset = hit ? 2 : 4
                    const width = root.tileSize - inset * 2 + (horizontalLean ? stretch : -stretch * 0.5)
                    const height = root.tileSize - inset * 2 + (!horizontalLean ? stretch : -stretch * 0.5)

                    ctx.fillStyle = hit ? "#f4f0df" : (unit.type === "player" ? "#2f80ed" : "#d64545")
                    ctx.fillRect(unitX + inset, unitY + inset, width, height)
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

        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            width: 260
            height: 232
            color: "#19211d"
            border.color: "#33443b"
            radius: 6

            Column {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 6

                Repeater {
                    model: [
                        { label: "ATK", key: "attack" },
                        { label: "HP", key: "maxHp" },
                        { label: "ASPD", key: "attackSpeed" },
                        { label: "MSPD", key: "moveSpeed" },
                        { label: "LS", key: "lifeSteal" },
                        { label: "DASH", key: "dashCooldown" }
                    ]

                    Button {
                        width: parent.width
                        height: 30
                        text: modelData.label + " Lv." + gameController.upgradeLevel(modelData.key)
                              + "  Cost " + gameController.upgradeCost(modelData.key)
                        onClicked: {
                            gameController.upgrade(modelData.key)
                            refresh()
                        }
                    }
                }
            }
        }
    }

    function handleDirection(direction) {
        const now = Date.now()
        let dashed = false
        if (lastPressedDirection === direction && now - lastPressedAt <= 250) {
            if (direction === "up") {
                dashed = gameController.dashUp()
            } else if (direction === "down") {
                dashed = gameController.dashDown()
            } else if (direction === "left") {
                dashed = gameController.dashLeft()
            } else {
                dashed = gameController.dashRight()
            }
        }

        if (!dashed) {
            if (direction === "up") {
                gameController.moveUp()
            } else if (direction === "down") {
                gameController.moveDown()
            } else if (direction === "left") {
                gameController.moveLeft()
            } else {
                gameController.moveRight()
            }
        }

        lastPressedDirection = direction
        lastPressedAt = now
        refresh()
    }
}
