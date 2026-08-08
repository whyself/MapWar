import QtQuick
import QtQuick.Controls
import "components"

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    readonly property var controller: gameController
    property string screenState: "menu"
    property real selectedExperienceMultiplier: 1.0
    property real musicVolume: 0.7
    property real effectsVolume: 0.7
    property bool mediaMuted: false
    property bool historyVisible: false
    property var historyRecords: []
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
    property int lastRetributionSequence: 0
    readonly property int dashAnimationDurationMs: 250
    property double dashInputLockedUntilMs: 0
    property string facingDirection: "right"
    property bool paused: false
    property var attackOffsets: ({})
    property var hitEffects: ({})
    property var dashEffects: ({})
    property var deathEffects: ({})
    property var explosionEffects: []
    property var thornsEffects: ({})
    property var thornsBursts: []
    property var retributionFlashes: []
    property var skillCards: []
    property var currentSkillStatus: ({})
    property var currentBoss: ({})
    property var bossAttackWarnings: []
    property real renderCameraX: gameController.cameraX
    property real renderCameraY: gameController.cameraY

    onActiveChanged: {
        if (!active) gameScene.resetInputState()
    }

    function refresh() {
        refreshUnits()
        syncCameraToRenderedPlayer()
        refreshTilesIfNeeded()
        processCombatEvent()
        processDashEvent()
        processDeathEvent()
        processRetributionEvent()
        currentSkillStatus = gameController.skillStatus()
        skillCards = gameController.upgradeChoicePending ? gameController.skillUpgradeOptions() : []
        currentBoss = gameController.activeBoss()
        bossAttackWarnings = gameController.bossAttackTelegraphs()
        gameScene.requestPaint()
    }

    function resetRunPresentation() {
        renderedUnits = []
        attackOffsets = ({})
        hitEffects = ({})
        dashEffects = ({})
        deathEffects = ({})
        explosionEffects = []
        thornsEffects = ({})
        thornsBursts = []
        retributionFlashes = []
        lastCombatSequence = 0
        lastDashSequence = 0
        lastDeathSequence = 0
        lastRetributionSequence = 0
        tileCameraX = 2147483647
        tileCameraY = 2147483647
        lastTileColumns = 0
        lastTileRows = 0
        facingDirection = "right"
        dashInputLockedUntilMs = 0
        renderCameraX = gameController.cameraX
        renderCameraY = gameController.cameraY
        refresh()
    }

    function startGame() {
        gameController.startNewGame(selectedExperienceMultiplier)
        paused = false
        historyVisible = false
        screenState = "playing"
        resetRunPresentation()
        gameScene.forceActiveFocus()
    }

    function returnToMenu() {
        paused = false
        screenState = "menu"
        historyVisible = false
        historyRecords = gameController.topScores()
        gameScene.resetInputState()
    }

    function refreshTilesIfNeeded() {
        const nextTileCameraX = Math.round(renderCameraX)
        const nextTileCameraY = Math.round(renderCameraY)
        if (tileCameraX === nextTileCameraX
                && tileCameraY === nextTileCameraY
                && lastTileColumns === columns
                && lastTileRows === rows) {
            return
        }
        tileCameraX = nextTileCameraX
        tileCameraY = nextTileCameraY
        lastTileColumns = columns
        lastTileRows = rows
        tiles = gameController.visibleTilesAt(tileCameraX, tileCameraY, columns + 4, rows + 4)
    }

    function refreshUnits() {
        const nextUnits = gameController.visibleUnits()
        const previousById = ({})
        for (let i = 0; i < renderedUnits.length; ++i) {
            previousById[renderedUnits[i].id] = renderedUnits[i]
        }

        const updatedUnits = []
        for (let j = 0; j < nextUnits.length; ++j) {
            const unit = nextUnits[j]
            const previous = previousById[unit.id]
            updatedUnits.push({
                id: unit.id,
                type: unit.type,
                worldX: unit.worldX,
                worldY: unit.worldY,
                displayX: previous ? previous.displayX : unit.worldX,
                displayY: previous ? previous.displayY : unit.worldY,
                hp: unit.hp || 0,
                maxHp: unit.maxHp || 1,
                level: unit.level || 1,
                faction: unit.faction || "hostile",
                footprintSize: unit.footprintSize || 1,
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
        let playerRenderX = player.displayX
        let playerRenderY = player.displayY
        const dash = dashEffects[player.id]
        if (dash) {
            const duration = dash.duration || dashAnimationDurationMs
            const progress = 1 - Math.max(0, dash.ttl / duration)
            const eased = 1 - Math.pow(1 - progress, 3)
            playerRenderX = dash.fromX + (dash.toX - dash.fromX) * eased
            playerRenderY = dash.fromY + (dash.toY - dash.fromY) * eased
            const moved = Math.abs(playerRenderX - renderCameraX) > 0.001
                || Math.abs(playerRenderY - renderCameraY) > 0.001
            renderCameraX = playerRenderX
            renderCameraY = playerRenderY
            return moved
        }
        const nextX = renderCameraX + (playerRenderX - renderCameraX) * 0.42
        const nextY = renderCameraY + (playerRenderY - renderCameraY) * 0.42
        if (Math.abs(nextX - renderCameraX) <= 0.001
                && Math.abs(nextY - renderCameraY) <= 0.001) {
            return false
        }
        renderCameraX = nextX
        renderCameraY = nextY
        return true
    }

    function directionVector(direction) {
        if (direction === "up") return { x: 0, y: -1 }
        if (direction === "down") return { x: 0, y: 1 }
        if (direction === "left") return { x: -1, y: 0 }
        return { x: 1, y: 0 }
    }

    function processCombatEvent() {
        const event = gameController.lastCombatEvent()
        if (!event.sequence || event.sequence === lastCombatSequence) return
        lastCombatSequence = event.sequence
        const vector = directionVector(event.direction)
        attackOffsets[event.attackerId] = { x: vector.x * 0.22, y: vector.y * 0.22, ttl: 140 }
        hitEffects[event.targetId] = { ttl: 150 }
    }

    function processRetributionEvent() {
        const event = gameController.lastRetributionEvent()
        if (!event.sequence || event.sequence === lastRetributionSequence) return
        lastRetributionSequence = event.sequence
        thornsEffects[event.attackerId] = { ttl: 260 }
        thornsBursts.push({
            fromX: event.playerWorldX,
            fromY: event.playerWorldY,
            toX: event.attackerWorldX,
            toY: event.attackerWorldY,
            ttl: 260
        })
        retributionFlashes.push({
            worldX: event.playerWorldX,
            worldY: event.playerWorldY,
            ttl: 180,
            duration: 180
        })
    }

    function processDashEvent() {
        const event = gameController.lastDashEvent()
        if (!event.sequence || event.sequence === lastDashSequence) return
        lastDashSequence = event.sequence
        dashEffects[event.unitId] = {
            fromX: event.startWorldX,
            fromY: event.startWorldY,
            toX: event.endWorldX,
            toY: event.endWorldY,
            direction: event.direction,
            hitEnemy: event.hitEnemy,
            duration: dashAnimationDurationMs,
            ttl: dashAnimationDurationMs
        }
    }

    function processDeathEvent() {
        const event = gameController.lastDeathEvent()
        if (!event.sequence || event.sequence === lastDeathSequence) return
        lastDeathSequence = event.sequence
        deathEffects[event.unitId] = { worldX: event.worldX, worldY: event.worldY, ttl: 260 }
    }

    function moveDirection(direction) {
        if (screenState !== "playing" || paused || gameController.playerDead || gameController.upgradeChoicePending) return
        facingDirection = direction
        if (direction === "up") gameController.moveUp()
        else if (direction === "down") gameController.moveDown()
        else if (direction === "left") gameController.moveLeft()
        else gameController.moveRight()
        refresh()
    }

    function triggerDash(direction) {
        if (screenState !== "playing" || paused || gameController.playerDead || gameController.upgradeChoicePending
                || Date.now() < dashInputLockedUntilMs) return
        facingDirection = direction
        let dashed = false
        if (direction === "up") dashed = gameController.dashUp()
        else if (direction === "down") dashed = gameController.dashDown()
        else if (direction === "left") dashed = gameController.dashLeft()
        else dashed = gameController.dashRight()
        if (dashed) dashInputLockedUntilMs = Date.now() + dashAnimationDurationMs
        refresh()
    }

    function addExplosionEffects() {
        const player = renderedPlayer()
        if (!player) return
        const range = currentSkillStatus.explosionRange || 1
        const offset = range + 1
        const centers = [{ x: player.worldX, y: player.worldY }]
        if (currentSkillStatus.advancedExplosion) {
            centers.push({ x: player.worldX + offset, y: player.worldY })
            centers.push({ x: player.worldX - offset, y: player.worldY })
            centers.push({ x: player.worldX, y: player.worldY + offset })
            centers.push({ x: player.worldX, y: player.worldY - offset })
        }
        for (let i = 0; i < centers.length; ++i) {
            explosionEffects.push({ worldX: centers[i].x, worldY: centers[i].y,
                                      range: range, ttl: 360 })
        }
    }

    function triggerExplosion() {
        if (screenState !== "playing" || paused || gameController.playerDead || gameController.upgradeChoicePending) return
        if (gameController.explosion()) addExplosionEffects()
        refresh()
    }

    function chooseCard(index) {
        if (index < 0 || index >= skillCards.length) return
        chooseCardById(skillCards[index].id)
    }

    function chooseCardById(optionId) {
        gameController.chooseSkillUpgrade(optionId)
        gameScene.forceActiveFocus()
        refresh()
    }

    function updateAnimations(deltaMs) {
        let changed = false
        for (let i = 0; i < renderedUnits.length; ++i) {
            const unit = renderedUnits[i]
            const nextX = unit.displayX + (unit.worldX - unit.displayX) * 0.42
            const nextY = unit.displayY + (unit.worldY - unit.displayY) * 0.42
            if (Math.abs(nextX - unit.displayX) > 0.001
                    || Math.abs(nextY - unit.displayY) > 0.001) {
                unit.displayX = nextX
                unit.displayY = nextY
                changed = true
            }
        }
        changed = syncCameraToRenderedPlayer() || changed
        for (const dashId in dashEffects) {
            const dash = dashEffects[dashId]
            dash.ttl -= deltaMs
            if (dash.ttl <= 0) {
                for (let i = 0; i < renderedUnits.length; ++i) {
                    if (String(renderedUnits[i].id) === String(dashId)) {
                        renderedUnits[i].displayX = dash.toX
                        renderedUnits[i].displayY = dash.toY
                        if (renderedUnits[i].type === "player") {
                            renderCameraX = dash.toX
                            renderCameraY = dash.toY
                        }
                        break
                    }
                }
                delete dashEffects[dashId]
            }
            changed = true
        }
        const maps = [attackOffsets, hitEffects, deathEffects, thornsEffects]
        for (let m = 0; m < maps.length; ++m) {
            const effects = maps[m]
            for (const id in effects) {
                effects[id].ttl -= deltaMs
                if (effects[id].ttl <= 0) delete effects[id]
                changed = true
            }
        }
        for (let b = thornsBursts.length - 1; b >= 0; --b) {
            thornsBursts[b].ttl -= deltaMs
            if (thornsBursts[b].ttl <= 0) thornsBursts.splice(b, 1)
            changed = true
        }
        for (let r = retributionFlashes.length - 1; r >= 0; --r) {
            retributionFlashes[r].ttl -= deltaMs
            if (retributionFlashes[r].ttl <= 0) retributionFlashes.splice(r, 1)
            changed = true
        }
        for (let e = explosionEffects.length - 1; e >= 0; --e) {
            explosionEffects[e].ttl -= deltaMs
            if (explosionEffects[e].ttl <= 0) explosionEffects.splice(e, 1)
            changed = true
        }
        if (changed) renderedUnits = renderedUnits
    }

    Component.onCompleted: {
        historyRecords = gameController.topScores()
        refresh()
    }

    Timer {
        interval: 33
        running: root.screenState === "playing"
        repeat: true
        onTriggered: {
            if (!root.paused) gameController.update(interval)
            if (gameController.victory) {
                root.historyRecords = gameController.topScores()
                root.screenState = "victory"
                gameScene.resetInputState()
                root.refresh()
                return
            }
            root.refreshUnits()
            root.processCombatEvent()
            root.processDashEvent()
            root.processDeathEvent()
            root.processRetributionEvent()
            root.currentSkillStatus = gameController.skillStatus()
            root.skillCards = gameController.upgradeChoicePending
                ? gameController.skillUpgradeOptions() : []
            root.currentBoss = gameController.activeBoss()
            root.bossAttackWarnings = gameController.bossAttackTelegraphs()
            root.updateAnimations(interval)
            root.refreshTilesIfNeeded()
            gameScene.requestPaint()
        }
    }

    Shortcut { enabled: root.screenState === "playing"; sequence: "E"; onActivated: root.triggerExplosion() }
    Shortcut { enabled: root.screenState === "playing"; sequence: "1"; onActivated: root.chooseCard(0) }
    Shortcut { enabled: root.screenState === "playing"; sequence: "2"; onActivated: root.chooseCard(1) }
    Shortcut { enabled: root.screenState === "playing"; sequence: "3"; onActivated: root.chooseCard(2) }
    Shortcut {
        enabled: root.screenState === "playing"
            && !gameController.upgradeChoicePending && !gameController.playerDead
        sequence: "Esc"
        onActivated: {
            root.paused = !root.paused
            gameScene.forceActiveFocus()
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#101512"

        GameScene {
            id: gameScene
            anchors.fill: parent
            enabled: root.screenState === "playing"
            tileSize: root.tileSize
            columns: root.columns
            rows: root.rows
            tiles: root.tiles
            renderedUnits: root.renderedUnits
            attackOffsets: root.attackOffsets
            hitEffects: root.hitEffects
            dashEffects: root.dashEffects
            deathEffects: root.deathEffects
            explosionEffects: root.explosionEffects
            thornsEffects: root.thornsEffects
            thornsBursts: root.thornsBursts
            retributionFlashes: root.retributionFlashes
            bossAttackWarnings: root.bossAttackWarnings
            renderCameraX: root.renderCameraX
            renderCameraY: root.renderCameraY
            onMoveRequested: direction => root.moveDirection(direction)
            onDashRequested: direction => root.triggerDash(direction)
        }

        HudPanel {
            visible: root.screenState !== "menu"
            anchors.fill: parent
            gameController: root.controller
            skillStatus: root.currentSkillStatus
            facingDirection: root.facingDirection
        }

        BossHealthBar {
            visible: root.screenState !== "menu" && Object.keys(root.currentBoss).length > 0
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 12
            boss: root.currentBoss
        }

        SkillCardOverlay {
            visible: root.screenState === "playing" && gameController.upgradeChoicePending
            anchors.fill: parent
            cards: root.skillCards
            onCardChosen: optionId => root.chooseCardById(optionId)
            onSkipChosen: {
                gameController.skipSkillUpgrade()
                gameScene.forceActiveFocus()
                root.refresh()
            }
        }

        PauseOverlay {
            visible: root.screenState === "playing" && root.paused
                && !gameController.upgradeChoicePending && !gameController.playerDead
            anchors.centerIn: parent
        }

        GameOverOverlay {
            visible: root.screenState === "playing" && gameController.playerDead
            anchors.fill: parent
            deathCount: gameController.playerDeathCount
            onRespawnRequested: {
                if (gameController.respawn()) {
                    root.paused = false
                    gameScene.forceActiveFocus()
                    root.refresh()
                }
            }
        }

        VictoryOverlay {
            visible: root.screenState === "victory"
            anchors.fill: parent
            score: gameController.score
            deathCount: gameController.playerDeathCount
            clearTimeMs: gameController.elapsedMs
            experienceMultiplier: gameController.experienceMultiplier
            completedAt: gameController.victoryCompletedAt
            onMenuRequested: root.returnToMenu()
            onReplayRequested: root.startGame()
        }

        StartMenu {
            visible: root.screenState === "menu"
            anchors.fill: parent
            experienceMultiplier: root.selectedExperienceMultiplier
            musicVolume: root.musicVolume
            effectsVolume: root.effectsVolume
            muted: root.mediaMuted
            historyRecords: root.historyRecords
            historyVisible: root.historyVisible
            onStartRequested: root.startGame()
            onHistoryRequested: {
                root.historyRecords = gameController.topScores()
                root.historyVisible = true
            }
            onHistoryBackRequested: root.historyVisible = false
            onExperienceMultiplierSelected: value => root.selectedExperienceMultiplier = value
            onMusicVolumeSelected: value => root.musicVolume = value
            onEffectsVolumeSelected: value => root.effectsVolume = value
            onMutedSelected: value => root.mediaMuted = value
        }
    }
}
