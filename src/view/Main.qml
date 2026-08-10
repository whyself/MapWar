// 顶层 QML 窗口：管理菜单/游戏模式，轮询控制器，并把模型快照连接到场景、HUD 和各种覆盖层。
//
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
    property real selectedDamageMultiplier: 1.0
    property int selectedOpeningDrawCount: 1
    property real musicVolume: 0.7
    property real effectsVolume: 0.7
    property bool mediaMuted: false
    property var historyRecords: []
    property int tileSize: 42
    property int columns: Math.ceil(width / tileSize) + 2
    property int rows: Math.ceil(height / tileSize) + 2
    property var tiles: []
    property var renderedUnits: []
    property var unitFacingDirections: ({})
    property int tileCameraX: 2147483647
    property int tileCameraY: 2147483647
    property int lastTileColumns: 0
    property int lastTileRows: 0
    property int lastCombatSequence: 0
    property int lastDashSequence: 0
    property int lastDeathSequence: 0
    property int lastRetributionSequence: 0
    property int lastFlashBombCastSequence: 0
    property int lastFlashBombDetonationSequence: 0
    property int lastBossArrivalSequence: 0
    property int lastBossLandingSequence: 0
    property int lastStoneBreakSequence: 0
    readonly property int dashAnimationDurationMs: 250
    readonly property int slimeMoveAnimationDurationMs: 430
    readonly property int slimeDeathAnimationDurationMs: 705
    property double dashInputLockedUntilMs: 0
    property string facingDirection: "right"
    property bool paused: false
    property var attackOffsets: ({})
    property var hitEffects: ({})
    property var dashEffects: ({})
    property var deathEffects: ({})
    property var explosionEffects: []
    property var flashBombEffects: ({})
    property var bossArrivalEffects: ({})
    property var stoneBreakEffects: []
    property var retributionFlashes: []
    property var skillCards: []
    property var currentSkillStatus: ({})
    property var currentBoss: ({})
    property var bossAttackWarnings: []
    property real renderCameraX: gameController.cameraX
    property real renderCameraY: gameController.cameraY
    property real presentationTimeMs: 0

    onActiveChanged: {
        if (!active) gameScene.resetInputState()
    }

    function refresh() {
        // 一次刷新先同步模型快照，再消费带序号的表现事件，最后请求重绘。
        refreshUnits()
        syncCameraToRenderedPlayer()
        refreshTilesIfNeeded()
        processCombatEvent()
        processDashEvent()
        processDeathEvent()
        processRetributionEvent()
        processFlashBombEvents()
        processBossEvents()
        processStoneBreakEvent()
        refreshTilesIfNeeded()
        currentSkillStatus = gameController.skillStatus()
        skillCards = gameController.upgradeChoicePending ? gameController.skillUpgradeOptions() : []
        currentBoss = gameController.activeBoss()
        bossAttackWarnings = gameController.bossAttackTelegraphs()
        gameScene.requestPaint()
    }

    function resetRunPresentation() {
        renderedUnits = []
        unitFacingDirections = ({})
        attackOffsets = ({})
        hitEffects = ({})
        dashEffects = ({})
        deathEffects = ({})
        explosionEffects = []
        flashBombEffects = ({})
        bossArrivalEffects = ({})
        stoneBreakEffects = []
        retributionFlashes = []
        lastCombatSequence = 0
        lastDashSequence = 0
        lastDeathSequence = 0
        lastRetributionSequence = 0
        lastFlashBombCastSequence = 0
        lastFlashBombDetonationSequence = 0
        lastBossArrivalSequence = 0
        lastBossLandingSequence = 0
        lastStoneBreakSequence = 0
        tileCameraX = 2147483647
        tileCameraY = 2147483647
        lastTileColumns = 0
        lastTileRows = 0
        facingDirection = "right"
        dashInputLockedUntilMs = 0
        presentationTimeMs = 0
        renderCameraX = gameController.cameraX
        renderCameraY = gameController.cameraY
        refresh()
    }

    function startGame() {
        gameController.startNewGame(selectedExperienceMultiplier,
                                     selectedOpeningDrawCount,
                                     selectedDamageMultiplier)
        paused = false
        screenState = "playing"
        resetRunPresentation()
        gameScene.forceActiveFocus()
    }

    function returnToMenu() {
        paused = false
        screenState = "menu"
        historyRecords = gameController.topScores()
        gameScene.resetInputState()
    }

    function refreshTilesIfNeeded() {
        // 只有摄像机或窗口尺寸改变时才重新序列化地块，减少 QML 数据分配。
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
        // 通过单位 id 对齐前后快照，保留显示坐标并让场景平滑插值移动。
        const nextUnits = gameController.visibleUnits()
        const refreshTimestamp = presentationTimeMs
        const previousById = ({})
        for (let i = 0; i < renderedUnits.length; ++i) {
            previousById[renderedUnits[i].id] = renderedUnits[i]
        }

        const updatedUnits = []
        for (let j = 0; j < nextUnits.length; ++j) {
            const unit = nextUnits[j]
            const previous = previousById[unit.id]
            let moveDirection = unit.moveDirection || (previous ? previous.moveDirection : "down")
            let moveAnimationStartedAt = previous ? previous.moveAnimationStartedAt : -10000
            const moved = previous && (unit.worldX !== previous.worldX || unit.worldY !== previous.worldY)
            if (moved) {
                const deltaX = unit.worldX - previous.worldX
                const deltaY = unit.worldY - previous.worldY
                if (Math.abs(deltaX) > Math.abs(deltaY)) {
                    moveDirection = deltaX < 0 ? "left" : "right"
                } else {
                    moveDirection = deltaY < 0 ? "up" : "down"
                }
                moveAnimationStartedAt = refreshTimestamp
            }
            if (!moved && unitFacingDirections[unit.id])
                moveDirection = unitFacingDirections[unit.id]
            unitFacingDirections[unit.id] = moveDirection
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
                bossEntryRemainingMs: unit.bossEntryRemainingMs || 0,
                bossEntryDurationMs: unit.bossEntryDurationMs || 0,
                poisonDps: unit.poisonDps || 0,
                poisonRemainingMs: unit.poisonRemainingMs || 0,
                poisoned: unit.poisoned === true || (unit.poisonRemainingMs || 0) > 0,
                elite: unit.elite || false,
                moveDirection: moveDirection,
                moveAnimationStartedAt: moveAnimationStartedAt,
                moveAnimationDurationMs: unit.type === "player" ? 300 : slimeMoveAnimationDurationMs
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
        // 按事件序号消费攻击事件，生成短暂的命中闪光和攻击偏移。
        const events = gameController.combatEventsSince(lastCombatSequence)
        for (let i = 0; i < events.length; ++i) {
            const event = events[i]
            if (!event.sequence) continue
            lastCombatSequence = Math.max(lastCombatSequence, event.sequence)
            const vector = directionVector(event.direction)
            let ordinarySlime = false
            let bossSlime = false
            let playerAttack = false
            let allySlime = false
            let playerTarget = false
            for (let u = 0; u < renderedUnits.length; ++u) {
                const unit = renderedUnits[u]
                if (String(unit.id) === String(event.attackerId)) {
                    ordinarySlime = unit.type === "enemy"
                    bossSlime = unit.type === "boss"
                    playerAttack = unit.type === "player"
                    allySlime = unit.type === "ally"
                }
                if (String(unit.id) === String(event.targetId))
                    playerTarget = unit.type === "player"
            }
            const duration = (ordinarySlime || bossSlime || allySlime) ? 420
                : (playerAttack ? 360 : 140)
            if (ordinarySlime || bossSlime || allySlime || playerAttack) {
                unitFacingDirections[event.attackerId] = event.direction
            }
            attackOffsets[event.attackerId] = {
                x: vector.x * ((ordinarySlime || bossSlime || allySlime) ? 0.08 : 0.22),
                y: vector.y * ((ordinarySlime || bossSlime || allySlime) ? 0.08 : 0.22),
                ttl: duration,
                duration: duration,
                direction: event.direction
            }
            if (!playerTarget) hitEffects[event.targetId] = { ttl: 150 }
        }
    }

    function processRetributionEvent() {
        const event = gameController.lastRetributionEvent()
        const status = gameController.skillStatus()
        if (!status.retributionUnlocked) {
            if (event.sequence)
                lastRetributionSequence = Math.max(lastRetributionSequence, event.sequence)
            return
        }
        if (!event.sequence || event.sequence === lastRetributionSequence) return
        lastRetributionSequence = event.sequence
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
        const duration = event.ordinaryEnemy ? slimeDeathAnimationDurationMs : 260
        const lastDirection = unitFacingDirections[event.unitId] || "down"
        deathEffects[event.unitId] = {
            worldX: event.worldX,
            worldY: event.worldY,
            ordinaryEnemy: event.ordinaryEnemy || false,
            backFacing: lastDirection === "up",
            duration: duration,
            ttl: duration
        }
        delete unitFacingDirections[event.unitId]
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

    function processFlashBombEvents() {
        const castEvent = gameController.lastFlashBombCastEvent()
        if (castEvent.sequence && castEvent.sequence !== lastFlashBombCastSequence) {
            lastFlashBombCastSequence = castEvent.sequence
            const duration = Math.max(1, castEvent.fuseMs || 650)
            flashBombEffects[String(castEvent.objectId)] = {
                objectId: castEvent.objectId,
                originWorldX: castEvent.originWorldX,
                originWorldY: castEvent.originWorldY,
                centers: castEvent.centers || [],
                range: castEvent.range || 0,
                evolved: castEvent.evolved || false,
                duration: duration,
                ttl: duration
            }
        }

        const detonationEvent = gameController.lastFlashBombDetonationEvent()
        if (!detonationEvent.sequence
                || detonationEvent.sequence === lastFlashBombDetonationSequence) return
        lastFlashBombDetonationSequence = detonationEvent.sequence
        delete flashBombEffects[String(detonationEvent.objectId)]
        const centers = detonationEvent.centers || []
        explosionEffects = explosionEffects.concat([{
            objectId: detonationEvent.objectId,
            centers: centers,
            independent: true,
            range: detonationEvent.range || 0,
            duration: 420,
            ttl: 420
        }])
    }

    function processBossEvents() {
        const arrival = gameController.lastBossArrivalEvent()
        if (arrival.sequence && arrival.sequence !== lastBossArrivalSequence) {
            lastBossArrivalSequence = arrival.sequence
            bossArrivalEffects[String(arrival.bossId)] = {
                worldX: arrival.worldX,
                worldY: arrival.worldY,
                duration: arrival.durationMs || 900,
                ttl: arrival.durationMs || 900
            }
        }

        const landing = gameController.lastBossLandingEvent()
        if (!landing.sequence || landing.sequence === lastBossLandingSequence) return
        lastBossLandingSequence = landing.sequence
        delete bossArrivalEffects[String(landing.bossId)]
    }

    function processStoneBreakEvent() {
        const event = gameController.lastStoneBreakEvent()
        if (!event.sequence || event.sequence === lastStoneBreakSequence) return
        lastStoneBreakSequence = event.sequence
        const destroyed = event.cells || []
        const nextEffects = []
        const maxStoneEffects = Math.min(36, destroyed.length)
        for (let i = 0; i < maxStoneEffects; ++i) {
            nextEffects.push({
                worldX: destroyed[i].worldX,
                worldY: destroyed[i].worldY,
                duration: 480,
                ttl: 480
            })
        }
        if (nextEffects.length > 0) stoneBreakEffects = stoneBreakEffects.concat(nextEffects)
        if (destroyed.length > 0) {
            lastTileColumns = 0
            lastTileRows = 0
        }
    }

    function triggerExplosion() {
        if (screenState !== "playing" || paused || gameController.playerDead || gameController.upgradeChoicePending) return
        gameController.explosion()
        refresh()
    }

    function chooseCard(index) {
        if (index < 0 || index >= skillCards.length) return
        if (skillCardOverlay.visible) {
            skillCardOverlay.requestSelection(index, skillCards[index].id)
            return
        }
        chooseCardById(skillCards[index].id)
    }

    function chooseCardById(optionId) {
        gameController.chooseSkillUpgrade(optionId)
        gameScene.forceActiveFocus()
        refresh()
    }

    function updateAnimations(deltaMs) {
        // 表现时钟独立于模拟时钟，用于推进插值、残影、死亡和技能动画。
        if (paused) return
        let changed = false
        presentationTimeMs += deltaMs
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
        const maps = [attackOffsets, hitEffects, deathEffects]
        for (let m = 0; m < maps.length; ++m) {
            const effects = maps[m]
            for (const id in effects) {
                effects[id].ttl -= deltaMs
                if (effects[id].ttl <= 0) delete effects[id]
                changed = true
            }
        }
        for (let r = retributionFlashes.length - 1; r >= 0; --r) {
            retributionFlashes[r].ttl -= deltaMs
            if (retributionFlashes[r].ttl <= 0) retributionFlashes.splice(r, 1)
            changed = true
        }
        let explosionEffectsRemoved = false
        for (let e = explosionEffects.length - 1; e >= 0; --e) {
            explosionEffects[e].ttl -= deltaMs
            if (explosionEffects[e].ttl <= 0) {
                explosionEffects.splice(e, 1)
                explosionEffectsRemoved = true
            }
            changed = true
        }
        if (explosionEffectsRemoved) explosionEffects = explosionEffects.slice()
        for (const bombId in flashBombEffects) {
            flashBombEffects[bombId].ttl -= deltaMs
            if (flashBombEffects[bombId].ttl <= 0) delete flashBombEffects[bombId]
            changed = true
        }
        for (const arrivalId in bossArrivalEffects) {
            bossArrivalEffects[arrivalId].ttl -= deltaMs
            if (bossArrivalEffects[arrivalId].ttl <= 0)
                delete bossArrivalEffects[arrivalId]
            changed = true
        }
        let stoneBreakEffectsRemoved = false
        for (let s = stoneBreakEffects.length - 1; s >= 0; --s) {
            stoneBreakEffects[s].ttl -= deltaMs
            if (stoneBreakEffects[s].ttl <= 0) {
                stoneBreakEffects.splice(s, 1)
                stoneBreakEffectsRemoved = true
            }
            changed = true
        }
        if (stoneBreakEffectsRemoved) stoneBreakEffects = stoneBreakEffects.slice()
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
            root.processFlashBombEvents()
            root.processBossEvents()
            root.processStoneBreakEvent()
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
            flashBombEffects: root.flashBombEffects
            retributionFlashes: root.retributionFlashes
            bossAttackWarnings: root.bossAttackWarnings
            bossArrivalEffects: root.bossArrivalEffects
            stoneBreakEffects: root.stoneBreakEffects
            renderCameraX: root.renderCameraX
            renderCameraY: root.renderCameraY
            animationTimeMs: root.presentationTimeMs
            facingDirection: root.facingDirection
            skillStatus: root.currentSkillStatus
            onMoveRequested: direction => root.moveDirection(direction)
            onDashRequested: direction => root.triggerDash(direction)
        }

        HudPanel {
            visible: root.screenState !== "menu"
            anchors.fill: parent
            gameController: root.controller
            skillStatus: root.currentSkillStatus
            boss: root.currentBoss
        }

        SkillCardOverlay {
            id: skillCardOverlay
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

        Rectangle {
            id: pauseScrim
            visible: root.screenState === "playing" && root.paused
                && !gameController.upgradeChoicePending && !gameController.playerDead
            anchors.fill: parent
            color: Qt.rgba(5 / 255, 10 / 255, 16 / 255, 0.48)

            MouseArea {
                anchors.fill: parent
            }
        }

        PauseOverlay {
            visible: pauseScrim.visible
            anchors.centerIn: parent
            onResumeRequested: {
                root.paused = false
                gameScene.forceActiveFocus()
            }
            onReturnToMenuRequested: root.returnToMenu()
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
            damageMultiplier: root.selectedDamageMultiplier
            openingDrawCount: root.selectedOpeningDrawCount
            musicVolume: root.musicVolume
            effectsVolume: root.effectsVolume
            muted: root.mediaMuted
            historyRecords: root.historyRecords
            onStartRequested: root.startGame()
            onExitRequested: Qt.quit()
            onExperienceMultiplierSelected: value => root.selectedExperienceMultiplier = value
            onDamageMultiplierSelected: value => root.selectedDamageMultiplier = value
            onOpeningDrawCountSelected: value => root.selectedOpeningDrawCount = value
            onMusicVolumeSelected: value => root.musicVolume = value
            onEffectsVolumeSelected: value => root.effectsVolume = value
            onMutedSelected: value => root.mediaMuted = value
        }
    }
}
