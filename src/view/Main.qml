import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    property int tileSize: 42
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
    property int lastDeathSequence: 0
    property string facingDirection: "right"
    property bool paused: false
    property var attackOffsets: ({})
    property var hitEffects: ({})
    property var dashEffects: ({})
    property var deathEffects: ({})
    property var explosionEffects: []
    property var thornsEffects: ({})
    property var thornsBursts: []
    property var skillCards: []
    property var currentSkillStatus: ({})
    property real renderCameraX: gameController.cameraX
    property real renderCameraY: gameController.cameraY

    function skillStatusValue() {
        return currentSkillStatus
    }

    function refresh() {
        refreshTilesIfNeeded()
        refreshUnits()
        syncCameraToRenderedPlayer()
        processCombatEvent()
        processDashEvent()
        processDeathEvent()
        currentSkillStatus = gameController.skillStatus()
        skillCards = gameController.upgradeChoicePending ? gameController.skillUpgradeOptions() : []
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
                displayY: displayY,
                hp: unit.hp || 0,
                maxHp: unit.maxHp || 1,
                level: unit.level || 1,
                poisonDps: unit.poisonDps || 0,
                poisonRemainingMs: unit.poisonRemainingMs || 0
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

        const nextX = root.renderCameraX + (player.displayX - root.renderCameraX) * 0.42
        const nextY = root.renderCameraY + (player.displayY - root.renderCameraY) * 0.42
        if (Math.abs(nextX - root.renderCameraX) <= 0.001
                && Math.abs(nextY - root.renderCameraY) <= 0.001) {
            return false
        }

        root.renderCameraX = nextX
        root.renderCameraY = nextY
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
            ttl: 140
        }
        hitEffects[event.targetId] = {
            ttl: 150
        }

        const status = root.skillStatusValue()
        if (event.targetId === 1 && status.thornsPercent > 0) {
            thornsEffects[event.attackerId] = { ttl: 260 }
            thornsBursts.push({
                fromX: event.targetWorldX,
                fromY: event.targetWorldY,
                toX: event.attackerWorldX,
                toY: event.attackerWorldY,
                ttl: 260
            })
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
            direction: event.direction,
            hitEnemy: event.hitEnemy,
            ttl: 180
        }
    }

    function processDeathEvent() {
        const event = gameController.lastDeathEvent()
        if (!event.sequence || event.sequence === lastDeathSequence) {
            return
        }

        lastDeathSequence = event.sequence
        deathEffects[event.unitId] = {
            worldX: event.worldX,
            worldY: event.worldY,
            ttl: 260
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

    function moveDirection(direction) {
        if (paused || gameController.playerDead || gameController.upgradeChoicePending) {
            return
        }
        facingDirection = direction
        if (direction === "up") {
            gameController.moveUp()
        } else if (direction === "down") {
            gameController.moveDown()
        } else if (direction === "left") {
            gameController.moveLeft()
        } else {
            gameController.moveRight()
        }
        refresh()
    }

    function triggerDash() {
        if (paused || gameController.playerDead || gameController.upgradeChoicePending) {
            return
        }
        if (facingDirection === "up") {
            gameController.dashUp()
        } else if (facingDirection === "down") {
            gameController.dashDown()
        } else if (facingDirection === "left") {
            gameController.dashLeft()
        } else {
            gameController.dashRight()
        }
        refresh()
    }

    function addExplosionEffects() {
        const player = renderedPlayer()
        if (!player) {
            return
        }
        const status = root.skillStatusValue()
        const range = status.explosionRange || 1
        const offset = range + 1
        const centers = [{ x: player.worldX, y: player.worldY }]
        if (status.advancedExplosion) {
            centers.push({ x: player.worldX + offset, y: player.worldY })
            centers.push({ x: player.worldX - offset, y: player.worldY })
            centers.push({ x: player.worldX, y: player.worldY + offset })
            centers.push({ x: player.worldX, y: player.worldY - offset })
        }
        for (let i = 0; i < centers.length; ++i) {
            explosionEffects.push({ worldX: centers[i].x, worldY: centers[i].y, range: range, ttl: 360 })
        }
    }

    function triggerExplosion() {
        if (paused || gameController.playerDead || gameController.upgradeChoicePending) {
            return
        }
        if (gameController.explosion()) {
            addExplosionEffects()
        }
        refresh()
    }

    function chooseCard(index) {
        if (index < 0 || index >= skillCards.length) {
            return
        }
        gameController.chooseSkillUpgrade(skillCards[index].id)
        inputLayer.forceActiveFocus()
        refresh()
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
            if (!root.paused) {
                gameController.update(interval)
            }
            refreshTilesIfNeeded()
            refreshUnits()
            processCombatEvent()
            processDashEvent()
            processDeathEvent()
            root.currentSkillStatus = gameController.skillStatus()
            root.skillCards = gameController.upgradeChoicePending ? gameController.skillUpgradeOptions() : []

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

            for (const deathId in deathEffects) {
                deathEffects[deathId].ttl -= interval
                if (deathEffects[deathId].ttl <= 0) {
                    delete deathEffects[deathId]
                }
                changed = true
            }

            for (const thornId in thornsEffects) {
                thornsEffects[thornId].ttl -= interval
                if (thornsEffects[thornId].ttl <= 0) {
                    delete thornsEffects[thornId]
                }
                changed = true
            }

            for (let b = thornsBursts.length - 1; b >= 0; --b) {
                thornsBursts[b].ttl -= interval
                if (thornsBursts[b].ttl <= 0) {
                    thornsBursts.splice(b, 1)
                }
                changed = true
            }

            for (let e = explosionEffects.length - 1; e >= 0; --e) {
                explosionEffects[e].ttl -= interval
                if (explosionEffects[e].ttl <= 0) {
                    explosionEffects.splice(e, 1)
                }
                changed = true
            }

            if (changed) {
                renderedUnits = renderedUnits
            }
            mapCanvas.requestPaint()
        }
    }

    Shortcut { sequence: "W"; onActivated: root.moveDirection("up") }
    Shortcut { sequence: "Up"; onActivated: root.moveDirection("up") }
    Shortcut { sequence: "S"; onActivated: root.moveDirection("down") }
    Shortcut { sequence: "Down"; onActivated: root.moveDirection("down") }
    Shortcut { sequence: "A"; onActivated: root.moveDirection("left") }
    Shortcut { sequence: "Left"; onActivated: root.moveDirection("left") }
    Shortcut { sequence: "D"; onActivated: root.moveDirection("right") }
    Shortcut { sequence: "Right"; onActivated: root.moveDirection("right") }
    Shortcut { sequence: "Space"; onActivated: root.triggerDash() }
    Shortcut { sequence: "E"; onActivated: root.triggerExplosion() }
    Shortcut { sequence: "1"; onActivated: root.chooseCard(0) }
    Shortcut { sequence: "2"; onActivated: root.chooseCard(1) }
    Shortcut {
        sequence: "Esc"
        onActivated: {
            root.paused = !root.paused
            inputLayer.forceActiveFocus()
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
                    moveDirection("up")
                    event.accepted = true
                } else if (event.key === Qt.Key_Down || event.key === Qt.Key_S) {
                    moveDirection("down")
                    event.accepted = true
                } else if (event.key === Qt.Key_Left || event.key === Qt.Key_A) {
                    moveDirection("left")
                    event.accepted = true
                } else if (event.key === Qt.Key_Right || event.key === Qt.Key_D) {
                    moveDirection("right")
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

                for (let e = 0; e < root.explosionEffects.length; ++e) {
                    const effect = root.explosionEffects[e]
                    const progress = 1 - Math.max(0, effect.ttl / 360)
                    const centerX = (effect.worldX + 0.5 - viewStartX) * root.tileSize
                    const centerY = (effect.worldY + 0.5 - viewStartY) * root.tileSize
                    const radius = (effect.range + 0.4 + progress * 0.7) * root.tileSize
                    ctx.globalAlpha = Math.max(0, effect.ttl / 360)
                    ctx.strokeStyle = "#ffcf66"
                    ctx.lineWidth = 4
                    ctx.beginPath()
                    ctx.arc(centerX, centerY, radius, 0, Math.PI * 2)
                    ctx.stroke()
                    ctx.fillStyle = "rgba(255, 99, 71, 0.18)"
                    ctx.beginPath()
                    ctx.arc(centerX, centerY, radius * 0.75, 0, Math.PI * 2)
                    ctx.fill()
                    ctx.globalAlpha = 1
                }

                for (let j = 0; j < root.renderedUnits.length; ++j) {
                    const unit = root.renderedUnits[j]
                    const attack = root.attackOffsets[unit.id]
                    const hit = root.hitEffects[unit.id]
                    const dash = root.dashEffects[unit.id]
                    const thorn = root.thornsEffects[unit.id]
                    const attackProgress = attack ? Math.max(0, attack.ttl / 140) : 0
                    const leanX = attack ? attack.x * Math.sin(attackProgress * Math.PI) : 0
                    const leanY = attack ? attack.y * Math.sin(attackProgress * Math.PI) : 0
                    let displayX = unit.displayX
                    let displayY = unit.displayY
                    if (dash) {
                        const progress = 1 - Math.max(0, dash.ttl / 180)
                        const eased = 1 - Math.pow(1 - progress, 3)
                        displayX = dash.fromX + (dash.toX - dash.fromX) * eased
                        displayY = dash.fromY + (dash.toY - dash.fromY) * eased
                    }

                    const unitX = (displayX + leanX - viewStartX) * root.tileSize
                    const unitY = (displayY + leanY - viewStartY) * root.tileSize
                    const horizontalLean = Math.abs(leanX) > Math.abs(leanY)
                    const stretch = attack ? Math.sin(attackProgress * Math.PI) * 4 : 0
                    const poisoned = unit.type === "enemy" && unit.poisonRemainingMs > 0
                    const poisonPulse = poisoned ? (0.45 + 0.35 * Math.sin(Date.now() / 90)) : 0
                    const inset = hit ? 2 : 4
                    const width = root.tileSize - inset * 2 + (horizontalLean ? stretch : -stretch * 0.5)
                    const height = root.tileSize - inset * 2 + (!horizontalLean ? stretch : -stretch * 0.5)

                    if (poisoned) {
                        ctx.globalAlpha = poisonPulse
                        ctx.fillStyle = "#b362ff"
                        ctx.fillRect(unitX + 1, unitY + 1, root.tileSize - 2, root.tileSize - 2)
                        ctx.globalAlpha = 1
                    }

                    ctx.fillStyle = poisoned ? "#8e44ad" : (hit ? "#f4f0df" : (unit.type === "player" ? "#2f80ed" : "#d64545"))
                    ctx.fillRect(unitX + inset, unitY + inset, width, height)

                    if (thorn) {
                        ctx.strokeStyle = "#7df58b"
                        ctx.lineWidth = 3
                        ctx.strokeRect(unitX + 2, unitY + 2, root.tileSize - 4, root.tileSize - 4)
                    }

                    if (unit.type === "enemy") {
                        const hpRatio = Math.max(0, Math.min(1, unit.hp / Math.max(1, unit.maxHp)))
                        ctx.fillStyle = "rgba(0, 0, 0, 0.55)"
                        ctx.fillRect(unitX + 2, unitY - 7, root.tileSize - 4, 4)
                        ctx.fillStyle = hpRatio > 0.45 ? "#71e57f" : "#ff725f"
                        ctx.fillRect(unitX + 2, unitY - 7, (root.tileSize - 4) * hpRatio, 4)
                        ctx.fillStyle = "#ffffff"
                        ctx.font = "11px sans-serif"
                        ctx.fillText("Lv." + unit.level, unitX + 3, unitY - 10)
                        if (poisoned) {
                            ctx.fillStyle = "#d7a4ff"
                            ctx.fillText("毒 " + unit.poisonDps + "/秒", unitX + 4, unitY + root.tileSize + 10)
                        }
                    }
                }

                for (let b = 0; b < root.thornsBursts.length; ++b) {
                    const burst = root.thornsBursts[b]
                    const alpha = Math.max(0, burst.ttl / 260)
                    const x1 = (burst.fromX + 0.5 - viewStartX) * root.tileSize
                    const y1 = (burst.fromY + 0.5 - viewStartY) * root.tileSize
                    const x2 = (burst.toX + 0.5 - viewStartX) * root.tileSize
                    const y2 = (burst.toY + 0.5 - viewStartY) * root.tileSize
                    ctx.globalAlpha = alpha
                    ctx.strokeStyle = "#72ff88"
                    ctx.lineWidth = 3
                    ctx.beginPath()
                    ctx.moveTo(x1, y1)
                    ctx.lineTo(x2, y2)
                    ctx.stroke()
                    ctx.globalAlpha = 1
                }

                for (const deathId in root.deathEffects) {
                    const dead = root.deathEffects[deathId]
                    const progress = 1 - Math.max(0, dead.ttl / 260)
                    const centerX = (dead.worldX + 0.5 - viewStartX) * root.tileSize
                    const centerY = (dead.worldY + 0.5 - viewStartY) * root.tileSize
                    const alpha = Math.max(0, dead.ttl / 260)
                    const squareSize = root.tileSize * (0.95 - progress * 0.2)
                    ctx.globalAlpha = alpha
                    ctx.fillStyle = "#ffffff"
                    ctx.fillRect(centerX - squareSize / 2, centerY - squareSize / 2, squareSize, squareSize)
                    ctx.globalAlpha = 1
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 12
            width: 300
            height: 142
            color: "#19211d"
            border.color: "#33443b"
            radius: 6

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text { color: "white"; font.pixelSize: 18; text: "等级 " + gameController.playerLevel + "   生命 " + gameController.playerHp + " / " + gameController.playerMaxHp }
                ProgressBar { width: parent.width; height: 10; from: 0; to: gameController.playerExperienceToNextLevel; value: gameController.playerExperience }
                Text { color: "#d8e8d2"; font.pixelSize: 13; text: "经验 " + gameController.playerExperience + " / " + gameController.playerExperienceToNextLevel }
                Text {
                    color: "#9eb4a8"
                    font.pixelSize: 13
                    text: {
                        const status = root.skillStatusValue()
                        return "攻击 " + status.attackPower
                                + "  攻速 " + (1000 / status.attackCooldownMs).toFixed(1) + "/秒"
                                + "  移速 " + (1000 / status.moveCooldownMs).toFixed(1) + "/秒"
                    }
                }
                Text { color: "#9eb4a8"; font.pixelSize: 13; text: "摄像机 " + gameController.cameraX + ", " + gameController.cameraY }
            }
        }

        Rectangle {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 12
            width: 278
            height: 164
            color: "#19211d"
            border.color: "#33443b"
            radius: 6

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                Text { color: "#f5fff1"; font.pixelSize: 14; text: "技能" }
                SkillCooldownBar {
                    width: parent.width
                    label: "空格 冲刺"
                    cooldownMs: root.currentSkillStatus.dashCooldownMs || 1
                    remainingMs: root.currentSkillStatus.dashCooldownRemainingMs || 0
                }
                SkillCooldownBar {
                    width: parent.width
                    label: "E 爆炸"
                    cooldownMs: root.currentSkillStatus.explosionCooldownMs || 1
                    remainingMs: root.currentSkillStatus.explosionCooldownRemainingMs || 0
                }
                Text { color: "#9eb4a8"; font.pixelSize: 12; text: "反伤 " + Math.round(root.skillStatusValue().thornsPercent * 100) + "%  毒 " + root.skillStatusValue().poisonDamagePerSecond + "/秒" }
                Text { color: "#9eb4a8"; font.pixelSize: 12; text: "吸血 " + Math.round(root.skillStatusValue().lifeStealPercent * 100) + "%  面向 " + root.facingDirection }
            }
        }

        Rectangle {
            visible: gameController.upgradeChoicePending
            anchors.fill: parent
            color: Qt.rgba(0, 0, 0, 0.58)

            Row {
                anchors.centerIn: parent
                spacing: 24

                Repeater {
                    model: root.skillCards

                    Rectangle {
                        width: 260
                        height: 176
                        radius: 6
                        color: "#1d271f"
                        border.color: "#8fd694"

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
                                text: "选择"
                                onClicked: root.chooseCard(index)
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            visible: root.paused && !gameController.upgradeChoicePending && !gameController.playerDead
            anchors.centerIn: parent
            width: 220
            height: 78
            radius: 6
            color: Qt.rgba(20 / 255, 28 / 255, 24 / 255, 0.92)
            border.color: "#8fd694"
            Text { anchors.centerIn: parent; color: "white"; font.pixelSize: 24; text: "已暂停" }
        }

        Rectangle {
            visible: gameController.playerDead
            anchors.fill: parent
            color: Qt.rgba(80 / 255, 0, 0, 0.42)
            Text { anchors.centerIn: parent; color: "#ffe1df"; font.pixelSize: 34; text: "你已阵亡" }
        }
    }

    component SkillCooldownBar: Item {
        property string label: ""
        property int cooldownMs: 1
        property int remainingMs: 0
        height: 28
        property real readyRatio: cooldownMs <= 0 ? 1 : 1 - Math.max(0, remainingMs) / cooldownMs

        Rectangle {
            anchors.fill: parent
            color: "#0f1712"
            border.color: remainingMs <= 0 ? "#89e68c" : "#405149"
            radius: 4
        }
        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: parent.width * Math.max(0, Math.min(1, readyRatio))
            color: remainingMs <= 0 ? "#3c9a4d" : "#2f6f86"
            radius: 4
        }
        Text {
            anchors.centerIn: parent
            color: "white"
            font.pixelSize: 12
            text: label + (remainingMs <= 0 ? " 可用" : " " + (remainingMs / 1000).toFixed(1) + "秒")
        }
    }
}
