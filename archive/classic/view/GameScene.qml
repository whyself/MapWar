// 渲染摄像机窗口内的网格，包括地形、单位、攻击/冲刺效果、Boss 预警和精灵动画。
//
import QtQuick
import "BattleArt.js" as BattleArt

Item {
    id: scene

    required property int tileSize
    required property int columns
    required property int rows
    required property var tiles
    required property var renderedUnits
    required property var attackOffsets
    required property var hitEffects
    required property var dashEffects
    required property var deathEffects
    required property var explosionEffects
    required property var flashBombEffects
    required property var retributionFlashes
    required property var bossAttackWarnings
    required property var bossArrivalEffects
    required property var stoneBreakEffects
    required property real renderCameraX
    required property real renderCameraY
    required property real animationTimeMs
    required property string facingDirection
    required property var skillStatus

    signal moveRequested(string direction)
    signal dashRequested(string direction)

    property bool dashModifierHeld: false
    property string heldDirection: ""
    property bool upHeld: false
    property bool downHeld: false
    property bool leftHeld: false
    property bool rightHeld: false
    readonly property string grassTileSource: "assets/map/terrain-ai-grass-v2.png"
    readonly property string splitRockTileSource: "assets/map/obstacle-ai-split-rock-v2.png"
    readonly property string boulderTileSource: "assets/map/obstacle-ai-boulder-cluster-v2.png"
    readonly property string slimeMoveSource: "assets/characters/slime-enemy-move-strip-v2.png"
    readonly property string slimeMoveDownSource: "assets/characters/slime-enemy-move-down-strip-v3.png"
    readonly property string slimeMoveUpSource: "assets/characters/slime-enemy-move-up-strip-v3.png"
    readonly property string poisonedSlimeMoveSource: "assets/characters/slime-enemy-move-strip-v2-poison-v1.png"
    readonly property string poisonedSlimeMoveDownSource: "assets/characters/slime-enemy-move-down-strip-v3-poison-v1.png"
    readonly property string poisonedSlimeMoveUpSource: "assets/characters/slime-enemy-move-up-strip-v3-poison-v1.png"
    readonly property string slimeAttackSource: "assets/characters/slime-enemy-attack-strip-v2.png"
    readonly property string slimeAttackDownSource: "assets/characters/slime-enemy-attack-down-strip-v3.png"
    readonly property string slimeAttackUpSource: "assets/characters/slime-enemy-attack-up-strip-v3.png"
    readonly property string poisonedSlimeAttackSource: "assets/characters/slime-enemy-attack-strip-v2-poison-v1.png"
    readonly property string poisonedSlimeAttackDownSource: "assets/characters/slime-enemy-attack-down-strip-v3-poison-v1.png"
    readonly property string poisonedSlimeAttackUpSource: "assets/characters/slime-enemy-attack-up-strip-v3-poison-v1.png"
    readonly property string slimeDeathSource: "assets/characters/slime-enemy-death-strip-v3.png"
    readonly property string slimeDeathBackSource: "assets/characters/slime-enemy-death-back-strip-v4.png"
    readonly property string reanimatedSlimeMoveSource: "assets/characters/slime-reanimated-move-4dir-v3.png"
    readonly property string reanimatedSlimeAttackSource: "assets/characters/slime-reanimated-attack-4dir-v4.png"
    readonly property string heroIdleSource: "assets/characters/hero-idle-4dir-v2.png"
    readonly property string heroMoveSource: "assets/characters/hero-move-4dir-v2.png"
    readonly property string heroAttackSource: "assets/characters/hero-attack-4dir-v3.png"
    readonly property string heroDashSource: "assets/characters/hero-dash-4dir-v4.png"
    readonly property string flashBombSource: "assets/effects/flash-bomb-object-strip-v1.png"
    readonly property string bossEntrySource: "assets/effects/boss-entry-strip-v1.png"
    readonly property string stoneBreakSource: "assets/effects/stone-break-strip-v1.png"
    readonly property string stoneBreakBoulderSource: "assets/effects/stone-break-boulder-strip-v1.png"
    readonly property var stoneTileSources: [splitRockTileSource, boulderTileSource]
    readonly property int terrainVariantCount: 2
    readonly property int slimeFrameWidth: 160
    readonly property int slimeFrameHeight: 128
    readonly property int slimeFrameCount: 6
    readonly property int heroIdleFrameCount: 4
    readonly property int heroActionFrameCount: 6
    readonly property real heroDrawScale: tileSize * 1.95 / BattleArt.DIRECTIONAL_CELL_SIZE
    readonly property var heroAttackScaleByDirection: [1.214, 1.220, 1.343, 1.172]
    readonly property var heroDashScaleByDirectionAndFrame: [
        [1.175, 1.175, 1.175, 1.175, 1.175, 1.175],
        [1.220, 1.220, 1.220, 1.220, 1.220, 1.220],
        [1.175, 1.175, 1.175, 1.175, 1.175, 1.175],
        [1.301, 1.301, 1.301, 1.301, 1.301, 1.301]
    ]
    readonly property var heroMoveScaleByDirection: [
        [1.025, 1.025, 1.031, 1.031, 1.019, 1.025],
        [1.006, 1.006, 1.013, 1.025, 1.025, 1.032],
        [1.019, 1.038, 1.025, 1.031, 1.038, 1.031],
        [1.012, 1.012, 1.019, 1.006, 1.038, 1.025]
    ]
    readonly property real reanimatedSlimeDrawScale: tileSize * 1.70
        / BattleArt.DIRECTIONAL_CELL_SIZE

    focus: true

    function requestPaint() {
        // Canvas 不是每个属性变化都会自动重绘，因此由 Main.qml 在快照更新后显式请求。
        canvas.requestPaint()
    }

    function tileHash(worldX, worldY, salt) {
        // 用整数哈希给地块选择稳定的装饰变体，避免随机闪烁。
        return ((worldX * 73856093) ^ (worldY * 19349663) ^ salt) >>> 0
    }

    function tileVariant(worldX, worldY, salt) {
        return tileHash(worldX, worldY, salt) % terrainVariantCount
    }

    function drawTerrainTile(ctx, source, x, y) {
        // 这里把世界格坐标转换为摄像机局部像素坐标，并绘制对应地形贴图。
        ctx.drawImage(source,
                      0, 0, 42, 42,
                      Math.floor(x), Math.floor(y), tileSize + 1, tileSize + 1)
    }

    function drawSlimeFrame(ctx, source, frame, unitX, unitY, direction,
                            sourceFrameHeight, drawHeightFactor, footprintSize) {
        const sourceHeight = sourceFrameHeight || slimeFrameHeight
        const footprint = Math.max(1, footprintSize || 1)
        const isBoss = footprint >= 3
        const normalWidth = sourceHeight === 160 ? 2.0 : 1.6
        const normalHeight = drawHeightFactor || (sourceHeight === 160 ? 2.0 : 1.6)
            // Boss 使用普通史莱姆模板，并按占地范围等比放大。这样能保持原始宽高比，
            // 也让可见身体在每个 3x3 格边界中占据一致比例。
        const bossScale = isBoss ? footprint * 1.30 : 1
        const drawWidth = tileSize * normalWidth * bossScale
        const drawHeight = tileSize * normalHeight * bossScale
        const centerX = unitX + tileSize * footprint * 0.5
        const topY = unitY + tileSize * footprint - drawHeight * 0.97
        const facingLeft = direction === "left"

        ctx.save()
        if (facingLeft) {
            ctx.translate(centerX, 0)
            ctx.scale(-1, 1)
            ctx.drawImage(source,
                          frame * slimeFrameWidth, 0, slimeFrameWidth, sourceHeight,
                          -drawWidth * 0.5, topY, drawWidth, drawHeight)
        } else {
            ctx.drawImage(source,
                          frame * slimeFrameWidth, 0, slimeFrameWidth, sourceHeight,
                          centerX - drawWidth * 0.5, topY, drawWidth, drawHeight)
        }
        ctx.restore()
    }

    function directionForKey(key) {
        // 键盘方向同时决定移动向量和角色精灵朝向。
        if (key === Qt.Key_Up || key === Qt.Key_W) return "up"
        if (key === Qt.Key_Down || key === Qt.Key_S) return "down"
        if (key === Qt.Key_Left || key === Qt.Key_A) return "left"
        if (key === Qt.Key_Right || key === Qt.Key_D) return "right"
        return ""
    }

    function setDirectionHeld(direction, held) {
        if (direction === "up") upHeld = held
        else if (direction === "down") downHeld = held
        else if (direction === "left") leftHeld = held
        else if (direction === "right") rightHeld = held
    }

    function remainingHeldDirection() {
        if (upHeld) return "up"
        if (downHeld) return "down"
        if (leftHeld) return "left"
        if (rightHeld) return "right"
        return ""
    }

    function resetInputState() {
        // 切换菜单/暂停时清除按键缓存，防止恢复游戏后出现“粘键”移动。
        dashModifierHeld = false
        heldDirection = ""
        upHeld = false
        downHeld = false
        leftHeld = false
        rightHeld = false
    }

    onActiveFocusChanged: {
        if (!activeFocus) resetInputState()
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space) {
            dashModifierHeld = true
            if (!event.isAutoRepeat && heldDirection !== "") dashRequested(heldDirection)
            event.accepted = true
            return
        }
        const direction = directionForKey(event.key)
        if (direction === "") return
        setDirectionHeld(direction, true)
        heldDirection = direction
        if (dashModifierHeld) {
            if (!event.isAutoRepeat) dashRequested(direction)
        } else {
            moveRequested(direction)
        }
        event.accepted = true
    }

    Keys.onReleased: event => {
        if (event.key === Qt.Key_Space) {
            dashModifierHeld = false
            event.accepted = true
            return
        }
        const direction = directionForKey(event.key)
        if (direction !== "") {
            setDirectionHeld(direction, false)
            if (heldDirection === direction) heldDirection = remainingHeldDirection()
            event.accepted = true
        }
    }

    Canvas {
        id: canvas
        anchors.fill: parent

        Component.onCompleted: {
            loadImage(scene.grassTileSource)
            loadImage(scene.splitRockTileSource)
            loadImage(scene.boulderTileSource)
            loadImage(scene.slimeMoveSource)
            loadImage(scene.slimeMoveDownSource)
            loadImage(scene.slimeMoveUpSource)
            loadImage(scene.poisonedSlimeMoveSource)
            loadImage(scene.poisonedSlimeMoveDownSource)
            loadImage(scene.poisonedSlimeMoveUpSource)
            loadImage(scene.slimeAttackSource)
            loadImage(scene.slimeAttackDownSource)
            loadImage(scene.slimeAttackUpSource)
            loadImage(scene.poisonedSlimeAttackSource)
            loadImage(scene.poisonedSlimeAttackDownSource)
            loadImage(scene.poisonedSlimeAttackUpSource)
            loadImage(scene.slimeDeathSource)
            loadImage(scene.slimeDeathBackSource)
            loadImage(scene.reanimatedSlimeMoveSource)
            loadImage(scene.reanimatedSlimeAttackSource)
            loadImage(scene.heroIdleSource)
            loadImage(scene.heroMoveSource)
            loadImage(scene.heroAttackSource)
            loadImage(scene.heroDashSource)
            loadImage(scene.flashBombSource)
            loadImage(scene.bossEntrySource)
            loadImage(scene.stoneBreakSource)
            loadImage(scene.stoneBreakBoulderSource)
        }
        onImageLoaded: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            ctx.imageSmoothingEnabled = false
            const viewStartX = scene.renderCameraX - scene.columns / 2
            const viewStartY = scene.renderCameraY - scene.rows / 2
            const grassReady = isImageLoaded(scene.grassTileSource)

            for (let i = 0; i < scene.tiles.length; ++i) {
                const tile = scene.tiles[i]
                const x = (tile.worldX - viewStartX) * scene.tileSize
                const y = (tile.worldY - viewStartY) * scene.tileSize
                const isStone = tile.type === "stone"
                let tileSource = scene.grassTileSource
                if (isStone) {
                    const stoneVariant = scene.tileVariant(tile.worldX, tile.worldY, 0x6d2b79f5)
                    tileSource = scene.stoneTileSources[stoneVariant]
                }

                if (grassReady && isImageLoaded(tileSource)) {
                    scene.drawTerrainTile(ctx, tileSource, x, y)
                } else {
                    ctx.fillStyle = isStone ? "#a5a091" : "#7fcf63"
                    ctx.fillRect(x, y, scene.tileSize + 1, scene.tileSize + 1)
                }
            }

            for (let w = 0; w < scene.bossAttackWarnings.length; ++w) {
                const warning = scene.bossAttackWarnings[w]
                const duration = Math.max(1, warning.durationMs || 600)
                const progress = 1 - Math.max(0, warning.remainingMs / duration)
                const centerX = (warning.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (warning.worldY + 0.5 - viewStartY) * scene.tileSize
                BattleArt.drawBossSeismicWave(
                    ctx, centerX, centerY, scene.tileSize,
                    warning.footprintSize || 3, warning.radius || 8,
                    progress, 0.92)
            }

            if (isImageLoaded(scene.bossEntrySource)) {
                for (const arrivalId in scene.bossArrivalEffects) {
                    const arrival = scene.bossArrivalEffects[arrivalId]
                    const duration = Math.max(1, arrival.duration || 900)
                    const progress = 1 - Math.max(0, arrival.ttl / duration)
                    const centerX = (arrival.worldX - viewStartX) * scene.tileSize
                    const centerY = (arrival.worldY - viewStartY) * scene.tileSize
                    BattleArt.drawBossEntry(
                        ctx, scene.bossEntrySource, progress,
                        centerX, centerY, scene.tileSize, 0.96)
                }
            }

            if (isImageLoaded(scene.stoneBreakSource)
                    || isImageLoaded(scene.stoneBreakBoulderSource)) {
                for (let s = 0; s < scene.stoneBreakEffects.length; ++s) {
                    const stone = scene.stoneBreakEffects[s]
                    const duration = Math.max(1, stone.duration || 480)
                    const progress = 1 - Math.max(0, stone.ttl / duration)
                    const centerX = (stone.worldX + 0.5 - viewStartX) * scene.tileSize
                    const centerY = (stone.worldY + 0.5 - viewStartY) * scene.tileSize
                    const stoneVariant = scene.tileVariant(
                        stone.worldX, stone.worldY, 0x6d2b79f5)
                    const preferredSource = stoneVariant === 1
                        ? scene.stoneBreakBoulderSource : scene.stoneBreakSource
                    const stoneSource = isImageLoaded(preferredSource)
                        ? preferredSource : scene.stoneBreakSource
                    BattleArt.drawStoneBreak(
                        ctx, stoneSource, progress,
                        centerX, centerY, scene.tileSize, 0.88)
                }
            }

            // 预警几何来自权威施法事件，刻意绘制在单位下方；实体炸弹稍后再绘制。
            for (const flashId in scene.flashBombEffects) {
                const cast = scene.flashBombEffects[flashId]
                const castDuration = cast.duration || 650
                const castProgress = 1 - Math.max(0, cast.ttl / castDuration)
                const castCenters = cast.centers || []
                for (let c = 0; c < castCenters.length; ++c) {
                    const center = castCenters[c]
                    const centerX = (center.worldX + 0.5 - viewStartX) * scene.tileSize
                    const centerY = (center.worldY + 0.5 - viewStartY) * scene.tileSize
                    BattleArt.drawManhattanTelegraph(ctx, centerX, centerY,
                                                     cast.range || 0, scene.tileSize,
                                                     castProgress, 0.84)
                }
            }

            const depthSortedUnits = scene.renderedUnits.slice().sort((left, right) => {
                const leftDepth = left.displayY + (left.footprintSize || 1) * 0.5
                const rightDepth = right.displayY + (right.footprintSize || 1) * 0.5
                if (Math.abs(leftDepth - rightDepth) > 0.001) return leftDepth - rightDepth
                return left.displayX - right.displayX
            })
            for (let j = 0; j < depthSortedUnits.length; ++j) {
                const unit = depthSortedUnits[j]
                const attack = scene.attackOffsets[unit.id]
                const hit = scene.hitEffects[unit.id]
                const dash = scene.dashEffects[unit.id]
                const attackDuration = attack ? (attack.duration || 140) : 140
                const attackProgress = attack ? Math.max(0, attack.ttl / attackDuration) : 0
                const leanX = attack ? attack.x * Math.sin(attackProgress * Math.PI) : 0
                const leanY = attack ? attack.y * Math.sin(attackProgress * Math.PI) : 0
                let displayX = unit.displayX
                let displayY = unit.displayY
                if (dash) {
                    const duration = dash.duration || 250
                    const progress = 1 - Math.max(0, dash.ttl / duration)
                    const eased = 1 - Math.pow(1 - progress, 3)
                    displayX = dash.fromX + (dash.toX - dash.fromX) * eased
                    displayY = dash.fromY + (dash.toY - dash.fromY) * eased
                }

                const footprint = unit.footprintSize || 1
                const bossAnchorOffset = unit.type === "boss" ? Math.floor(footprint / 2)
                    : (footprint - 1) / 2
                const unitX = (displayX + leanX - viewStartX - bossAnchorOffset) * scene.tileSize
                let unitY = (displayY + leanY - viewStartY - bossAnchorOffset) * scene.tileSize
                const horizontalLean = Math.abs(leanX) > Math.abs(leanY)
                const stretch = attack ? Math.sin(attackProgress * Math.PI) * 4 : 0
                const poisoned = (unit.type === "enemy" || unit.type === "boss")
                    && (unit.poisoned === true || unit.poisonRemainingMs > 0)
                const ordinarySlime = unit.type === "enemy"
                const bossUnit = unit.type === "boss"
                if (bossUnit && (unit.bossEntryRemainingMs || 0) > 0) {
                    const entryDuration = Math.max(1, unit.bossEntryDurationMs || 900)
                    const entryProgress = 1 - Math.max(0,
                                                        unit.bossEntryRemainingMs
                                                        / entryDuration)
                    unitY -= (1 - BattleArt.easeOutCubic(entryProgress))
                        * scene.tileSize * 6
                }
                const inset = hit ? 2 : 4
                const width = scene.tileSize * footprint - inset * 2 + (horizontalLean ? stretch : -stretch * 0.5)
                const height = scene.tileSize * footprint - inset * 2 + (!horizontalLean ? stretch : -stretch * 0.5)

                const slimeMoveReady = isImageLoaded(scene.slimeMoveSource)
                const slimeMoveDownReady = isImageLoaded(scene.slimeMoveDownSource)
                const slimeMoveUpReady = isImageLoaded(scene.slimeMoveUpSource)
                const slimeAttackReady = isImageLoaded(scene.slimeAttackSource)
                const slimeAttackDownReady = isImageLoaded(scene.slimeAttackDownSource)
                const slimeAttackUpReady = isImageLoaded(scene.slimeAttackUpSource)
                const slimeDirectionalReady = slimeMoveReady && slimeMoveDownReady
                    && slimeMoveUpReady && slimeAttackReady
                    && slimeAttackDownReady && slimeAttackUpReady
                const reanimatedSlimeReady = isImageLoaded(scene.reanimatedSlimeMoveSource)
                    && isImageLoaded(scene.reanimatedSlimeAttackSource)
                const heroIdleReady = isImageLoaded(scene.heroIdleSource)
                if (unit.type === "player" && heroIdleReady) {
                    const moveDuration = unit.moveAnimationDurationMs || 300
                    const heroMoveStartedAt = unit.moveAnimationStartedAt === undefined
                        ? -10000 : unit.moveAnimationStartedAt
                    const moveElapsed = scene.animationTimeMs - heroMoveStartedAt
                    const moving = moveElapsed >= 0 && moveElapsed < moveDuration
                    let heroSource = scene.heroIdleSource
                    let heroFrameCount = scene.heroIdleFrameCount
                    let heroProgress = (scene.animationTimeMs % 960) / 960
                    let heroDirection = scene.facingDirection || unit.moveDirection || "down"
                    let heroVisualScale = scene.heroDrawScale

                    if (moving && isImageLoaded(scene.heroMoveSource)) {
                        heroSource = scene.heroMoveSource
                        heroFrameCount = scene.heroActionFrameCount
                        heroProgress = Math.max(0, Math.min(0.999,
                                                           moveElapsed / moveDuration))
                    }
                    if (attack && isImageLoaded(scene.heroAttackSource)) {
                        heroSource = scene.heroAttackSource
                        heroFrameCount = scene.heroActionFrameCount
                        heroDirection = attack.direction || heroDirection
                        heroProgress = 1 - Math.max(0, attack.ttl / attackDuration)
                    }
                    if (dash && isImageLoaded(scene.heroDashSource)) {
                        const dashDuration = dash.duration || 250
                        heroSource = scene.heroDashSource
                        heroFrameCount = scene.heroActionFrameCount
                        heroDirection = dash.direction || heroDirection
                        heroProgress = 1 - Math.max(0, dash.ttl / dashDuration)
                        const dashFrame = BattleArt.animationFrame(
                            heroProgress, heroFrameCount, false)
                        heroVisualScale = scene.heroDrawScale
                            * scene.heroDashScaleByDirectionAndFrame[
                                BattleArt.directionRow(heroDirection)][dashFrame]

                        const fromAnchorX = (dash.fromX + 0.5 - viewStartX) * scene.tileSize
                        const fromAnchorY = (dash.fromY + 0.92 - viewStartY) * scene.tileSize
                        const toAnchorX = (dash.toX + 0.5 - viewStartX) * scene.tileSize
                        const toAnchorY = (dash.toY + 0.92 - viewStartY) * scene.tileSize
                        const afterimageFrame = BattleArt.animationFrame(
                            heroProgress, heroFrameCount, false)
                        BattleArt.drawHeroDashAfterimages(
                            ctx, heroSource, heroDirection, afterimageFrame, heroFrameCount,
                            fromAnchorX, fromAnchorY, toAnchorX, toAnchorY,
                            heroProgress, heroVisualScale)
                    }

                    let heroFrame = BattleArt.animationFrame(
                        heroProgress, heroFrameCount, heroSource === scene.heroIdleSource)
                    if (heroSource === scene.heroMoveSource) {
                        const directionRow = BattleArt.directionRow(heroDirection)
                        heroVisualScale = scene.heroDrawScale
                            * scene.heroMoveScaleByDirection[directionRow][heroFrame]
                    }
                    if (heroSource === scene.heroAttackSource) {
                        const directionRow = BattleArt.directionRow(heroDirection)
                        heroVisualScale = scene.heroDrawScale
                            * scene.heroAttackScaleByDirection[directionRow]
                    }
                    const heroAnchorX = (displayX + 0.5 - viewStartX) * scene.tileSize
                    const heroAnchorY = (displayY + 0.92 - viewStartY) * scene.tileSize
                    BattleArt.drawDirectionalFrame(ctx, heroSource, heroDirection,
                                                   heroFrame, heroFrameCount,
                                                   heroAnchorX, heroAnchorY,
                                                   heroVisualScale, 1)
                    if (hit) {
                        ctx.globalAlpha = 0.72
                        ctx.strokeStyle = "#ffffff"
                        ctx.lineWidth = 2
                        ctx.beginPath()
                        ctx.arc(heroAnchorX, heroAnchorY - scene.tileSize * 0.58,
                                scene.tileSize * 0.43, 0, Math.PI * 2)
                        ctx.stroke()
                        ctx.globalAlpha = 1
                    }
                } else if (unit.type === "ally" && reanimatedSlimeReady) {
                    const allyMoveDuration = unit.moveAnimationDurationMs || 430
                    const allyMoveStartedAt = unit.moveAnimationStartedAt === undefined
                        ? -10000 : unit.moveAnimationStartedAt
                    const allyMoveElapsed = scene.animationTimeMs - allyMoveStartedAt
                    const allyMoving = allyMoveElapsed >= 0
                        && allyMoveElapsed < allyMoveDuration
                    let allySource = scene.reanimatedSlimeMoveSource
                    let allyDirection = unit.moveDirection || "down"
                    let allyProgress = 0
                    let allyIdleOffsetY = 0

                    if (allyMoving) {
                        allyProgress = Math.max(0, Math.min(0.999,
                                                           allyMoveElapsed
                                                           / allyMoveDuration))
                    } else {
                        allyIdleOffsetY = Math.round(Math.sin(
                            (scene.animationTimeMs + unit.id * 83)
                            / 560 * Math.PI * 2) * 1.2)
                    }
                    if (attack) {
                        allySource = scene.reanimatedSlimeAttackSource
                        allyDirection = attack.direction || allyDirection
                        allyProgress = 1 - Math.max(0, attack.ttl / attackDuration)
                        allyIdleOffsetY = 0
                    }

                    const allyFrame = BattleArt.animationFrame(
                        allyProgress, scene.heroActionFrameCount, false)
                    const allyScale = scene.reanimatedSlimeDrawScale
                    const allyAnchorX = (displayX + 0.5 - viewStartX) * scene.tileSize
                    const allyAnchorY = (displayY + 0.92 - viewStartY) * scene.tileSize
                        + allyIdleOffsetY
                    BattleArt.drawDirectionalFrame(
                        ctx, allySource, allyDirection, allyFrame,
                        scene.heroActionFrameCount, allyAnchorX, allyAnchorY,
                        allyScale, 1)
                } else if ((ordinarySlime || bossUnit) && slimeDirectionalReady) {
                    const animationNow = scene.animationTimeMs
                    const moveDuration = unit.moveAnimationDurationMs || 430
                    const slimeMoveStartedAt = unit.moveAnimationStartedAt === undefined
                        ? -10000 : unit.moveAnimationStartedAt
                    const moveElapsed = animationNow - slimeMoveStartedAt
                    const moving = moveElapsed >= 0 && moveElapsed < moveDuration
                    let slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeMoveSource)
                        ? scene.poisonedSlimeMoveSource : scene.slimeMoveSource
                    let slimeFrame = 0
                    let slimeDirection = unit.moveDirection || "down"
                    let idleOffsetY = 0
                    let verticalFrame = false
                    if (slimeDirection === "down") {
                        slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeMoveDownSource)
                            ? scene.poisonedSlimeMoveDownSource : scene.slimeMoveDownSource
                        verticalFrame = true
                    } else if (slimeDirection === "up") {
                        slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeMoveUpSource)
                            ? scene.poisonedSlimeMoveUpSource : scene.slimeMoveUpSource
                        verticalFrame = true
                    }
                    if (moving) {
                        slimeFrame = Math.min(scene.slimeFrameCount - 1,
                                              Math.floor(moveElapsed * scene.slimeFrameCount
                                                         / moveDuration))
                    } else {
                        idleOffsetY = Math.round(Math.sin((animationNow + unit.id * 97)
                                                         / 520 * Math.PI * 2) * 1.5)
                    }
                    if (attack) {
                        const attackDuration = attack.duration || 420
                        const elapsed = Math.max(0, attackDuration - attack.ttl)
                        slimeDirection = attack.direction || "right"
                        verticalFrame = slimeDirection === "up" || slimeDirection === "down"
                        if (slimeDirection === "down") {
                            slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeAttackDownSource)
                                ? scene.poisonedSlimeAttackDownSource : scene.slimeAttackDownSource
                        } else if (slimeDirection === "up") {
                            slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeAttackUpSource)
                                ? scene.poisonedSlimeAttackUpSource : scene.slimeAttackUpSource
                        } else {
                            slimeSource = poisoned && isImageLoaded(scene.poisonedSlimeAttackSource)
                                ? scene.poisonedSlimeAttackSource : scene.slimeAttackSource
                        }
                        slimeFrame = Math.min(scene.slimeFrameCount - 1,
                                              Math.floor(elapsed * scene.slimeFrameCount
                                                         / attackDuration))
                        idleOffsetY = 0
                    }
                    scene.drawSlimeFrame(ctx, slimeSource, slimeFrame,
                                         unitX, unitY + idleOffsetY, slimeDirection,
                                         verticalFrame ? 160 : scene.slimeFrameHeight,
                                         verticalFrame ? 2.0 : 1.6,
                                         bossUnit ? footprint : 1)
                } else {
                    ctx.fillStyle = poisoned ? "#8e44ad"
                        : (hit ? "#f4f0df" : (unit.type === "player" ? "#2f80ed"
                           : (unit.type === "ally" ? "#32b9c7" : (unit.type === "boss" ? "#7d2235"
                              : "#d64545"))))
                    ctx.fillRect(unitX + inset, unitY + inset, width, height)
                }

                if (unit.type === "enemy" || unit.type === "boss" || unit.type === "ally") {
                    const hpRatio = Math.max(0, Math.min(1, unit.hp / Math.max(1, unit.maxHp)))
                    ctx.fillStyle = "rgba(0, 0, 0, 0.55)"
                    ctx.fillRect(unitX + 2, unitY - 7, scene.tileSize * footprint - 4, 4)
                    ctx.fillStyle = hpRatio > 0.45 ? "#71e57f" : "#ff725f"
                    ctx.fillRect(unitX + 2, unitY - 7, (scene.tileSize * footprint - 4) * hpRatio, 4)
                    ctx.fillStyle = "#ffffff"
                    ctx.font = "11px sans-serif"
                    ctx.fillText("Lv." + unit.level, unitX + 3, unitY - 10)
                }
            }

            // 炸弹是世界对象，而不是绑定在玩家身上的临时圆形。每个进化爆炸落点都有独立实体，
            // 但共享权威施法对象的生命周期。
            for (const flashObjectId in scene.flashBombEffects) {
                const flashObject = scene.flashBombEffects[flashObjectId]
                const flashDuration = flashObject.duration || 650
                const flashProgress = 1 - Math.max(0, flashObject.ttl / flashDuration)
                const flashCenters = flashObject.centers || []
                const startX = (flashObject.originWorldX + 0.5 - viewStartX)
                    * scene.tileSize
                const startY = (flashObject.originWorldY + 0.34 - viewStartY)
                    * scene.tileSize
                const bombSprite = isImageLoaded(scene.flashBombSource)
                    ? scene.flashBombSource : null
                for (let f = 0; f < flashCenters.length; ++f) {
                    const target = flashCenters[f]
                    const targetX = (target.worldX + 0.5 - viewStartX) * scene.tileSize
                    const targetY = (target.worldY + 0.56 - viewStartY) * scene.tileSize
                    BattleArt.drawFlashBomb(ctx, {
                        startX: startX,
                        startY: startY,
                        targetX: targetX,
                        targetY: targetY,
                        stationary: f === 0,
                        arcHeight: scene.tileSize * (1.05 + f * 0.07),
                        rotationTurns: 1.05 + f * 0.12
                    }, flashProgress, scene.tileSize, bombSprite, 6)
                }
            }

            for (let r = 0; r < scene.retributionFlashes.length; ++r) {
                const flash = scene.retributionFlashes[r]
                const duration = flash.duration || 180
                const progress = 1 - Math.max(0, flash.ttl / duration)
                const centerX = (flash.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (flash.worldY + 0.5 - viewStartY) * scene.tileSize
                BattleArt.drawRetributionFlash(ctx, centerX, centerY, progress,
                                               scene.tileSize * 0.48)
            }

            for (let e = 0; e < scene.explosionEffects.length; ++e) {
                const effect = scene.explosionEffects[e]
                const effectDuration = effect.duration || 430
                const progress = 1 - Math.max(0, effect.ttl / effectDuration)
                const centers = []
                const effectCenters = effect.centers || []
                if (effectCenters.length > 0) {
                    for (let c = 0; c < effectCenters.length; ++c) {
                        centers.push({
                            x: (effectCenters[c].worldX + 0.5 - viewStartX)
                                * scene.tileSize,
                            y: (effectCenters[c].worldY + 0.5 - viewStartY)
                                * scene.tileSize
                        })
                    }
                } else {
                    centers.push({
                        x: (effect.worldX + 0.5 - viewStartX) * scene.tileSize,
                        y: (effect.worldY + 0.5 - viewStartY) * scene.tileSize
                    })
                }
                BattleArt.drawManhattanDetonationBatch(
                    ctx, centers, effect.range || 0, scene.tileSize, progress, 1)
            }

            for (const deathId in scene.deathEffects) {
                const dead = scene.deathEffects[deathId]
                const duration = dead.duration || 260
                const progress = 1 - Math.max(0, dead.ttl / duration)
                const centerX = (dead.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (dead.worldY + 0.5 - viewStartY) * scene.tileSize
                const slimeDeathSprite = dead.backFacing
                    ? scene.slimeDeathBackSource : scene.slimeDeathSource
                if (dead.ordinaryEnemy && isImageLoaded(slimeDeathSprite)) {
                    const frame = Math.min(scene.slimeFrameCount - 1,
                                           Math.floor(progress * scene.slimeFrameCount))
                    scene.drawSlimeFrame(ctx, slimeDeathSprite, frame,
                                         centerX - scene.tileSize * 0.5,
                                         centerY - scene.tileSize * 0.5,
                                         "right")
                } else {
                    const alpha = Math.max(0, dead.ttl / duration)
                    const squareSize = scene.tileSize * (0.95 - progress * 0.2)
                    ctx.globalAlpha = alpha
                    ctx.fillStyle = "#ffffff"
                    ctx.fillRect(centerX - squareSize / 2, centerY - squareSize / 2,
                                 squareSize, squareSize)
                    ctx.globalAlpha = 1
                }
            }
        }
    }
}
