// GameScene 使用的确定性 Canvas 绘制工具。调用方传入动画进度，本模块不读取时钟，也不保存游戏状态。
//
.pragma library

// 为 GameScene 的 QML Canvas 提供无状态绘制辅助函数。
//
// 精灵图约定：
//   - 每个朝向单元格为 192 x 192 像素；
//   - 行顺序为下/正面、左、右、上/背面；
//   - 每个单元格中固定的脚部锚点为 (96, 174)。
//
// 所有动画时间和进度都由调用方传入。本模块不读取墙上时钟，保证绘制可重复且易测试。

var DIRECTIONAL_CELL_SIZE = 192
var DIRECTIONAL_FEET_ANCHOR_X = 96
var DIRECTIONAL_FEET_ANCHOR_Y = 174
var FLASH_BOMB_FLIGHT_FRACTION = 420 / 650

function clamp01(value) {
    return Math.max(0, Math.min(1, Number(value) || 0))
}

function directionRow(direction) {
    if (direction === "left") return 1
    if (direction === "right") return 2
    if (direction === "up") return 3
    return 0
}

function directionVector(direction) {
    if (direction === "left") return { x: -1, y: 0 }
    if (direction === "right") return { x: 1, y: 0 }
    if (direction === "up") return { x: 0, y: -1 }
    return { x: 0, y: 1 }
}

function animationFrame(progress, frameCount, loop) {
    var count = Math.max(1, Math.floor(frameCount || 1))
    var normalized = Number(progress) || 0
    if (loop) {
        normalized = normalized - Math.floor(normalized)
        if (normalized < 0) normalized += 1
    } else {
        normalized = clamp01(normalized)
        if (normalized >= 1) return count - 1
    }
    return Math.max(0, Math.min(count - 1, Math.floor(normalized * count)))
}

function easeOutCubic(value) {
    var inverse = 1 - clamp01(value)
    return 1 - inverse * inverse * inverse
}

function lerp(from, to, progress) {
    return from + (to - from) * progress
}

function drawDirectionalCellUnsafe(ctx, source, direction, frame, frameCount,
                                   anchorX, anchorY, drawScale) {
    var count = Math.max(1, Math.floor(frameCount || 1))
    var cellFrame = Math.max(0, Math.min(count - 1, Math.floor(frame || 0)))
    var scale = Math.max(0.001, Number(drawScale) || 1)
    var row = directionRow(direction)
    var size = DIRECTIONAL_CELL_SIZE * scale
    var destinationX = anchorX - DIRECTIONAL_FEET_ANCHOR_X * scale
    var destinationY = anchorY - DIRECTIONAL_FEET_ANCHOR_Y * scale

    ctx.drawImage(source,
                  cellFrame * DIRECTIONAL_CELL_SIZE,
                  row * DIRECTIONAL_CELL_SIZE,
                  DIRECTIONAL_CELL_SIZE,
                  DIRECTIONAL_CELL_SIZE,
                  destinationX, destinationY, size, size)
}

// 绘制一帧使用固定锚点的主角动画。anchorX/anchorY 是角色脚部在 Canvas 中的像素坐标，
// source 必须已由所属 Canvas 加载完成。
function drawDirectionalFrame(ctx, source, direction, frame, frameCount,
                              anchorX, anchorY, drawScale, opacity) {
    if (!ctx || !source) return
    ctx.save()
    try {
        ctx.imageSmoothingEnabled = false
        ctx.globalAlpha = opacity === undefined ? 1 : clamp01(opacity)
        drawDirectionalCellUnsafe(ctx, source, direction, frame, frameCount,
                                  anchorX, anchorY, drawScale)
    } finally {
        ctx.restore()
    }
}

// 沿冲刺已经经过的路径绘制恰好三个残影；当前主角帧仍由调用方负责绘制。
function drawHeroDashAfterimages(ctx, source, direction, frame, frameCount,
                                 fromAnchorX, fromAnchorY, toAnchorX, toAnchorY,
                                 progress, drawScale) {
    if (!ctx || !source) return
    ctx.save()
    try {
        ctx.imageSmoothingEnabled = false
        var eased = easeOutCubic(progress)
        var headX = lerp(fromAnchorX, toAnchorX, eased)
        var headY = lerp(fromAnchorY, toAnchorY, eased)
        var travelledX = headX - fromAnchorX
        var travelledY = headY - fromAnchorY
        var lags = [0.62, 0.40, 0.20]
        var alphas = [0.10, 0.18, 0.30]

        for (var i = 0; i < 3; ++i) {
            var imageX = headX - travelledX * lags[i]
            var imageY = headY - travelledY * lags[i]
            ctx.globalAlpha = alphas[i] * (0.45 + 0.55 * (1 - clamp01(progress)))
            ctx.shadowColor = i === 2 ? "#eaf4fa" : "#5fe5ff"
            ctx.shadowBlur = 5 + i * 2
            drawDirectionalCellUnsafe(ctx, source, direction, frame, frameCount,
                                      imageX, imageY, drawScale)
        }
    } finally {
        ctx.restore()
    }
}

function drawImpactCrossUnsafe(ctx, centerX, centerY, radius, alpha,
                               primaryColor, secondaryColor) {
    var diagonal = radius * 0.72
    ctx.globalAlpha = clamp01(alpha)
    ctx.lineCap = "round"
    ctx.strokeStyle = primaryColor
    ctx.lineWidth = Math.max(1, radius * 0.20)
    ctx.beginPath()
    ctx.moveTo(centerX - radius, centerY)
    ctx.lineTo(centerX + radius, centerY)
    ctx.moveTo(centerX, centerY - radius)
    ctx.lineTo(centerX, centerY + radius)
    ctx.stroke()

    ctx.strokeStyle = secondaryColor
    ctx.lineWidth = Math.max(1, radius * 0.08)
    ctx.beginPath()
    ctx.moveTo(centerX - diagonal, centerY - diagonal)
    ctx.lineTo(centerX + diagonal, centerY + diagonal)
    ctx.moveTo(centerX + diagonal, centerY - diagonal)
    ctx.lineTo(centerX - diagonal, centerY + diagonal)
    ctx.stroke()
}

// 为进化后的穿刺长枪绘制银青色双层轨迹。hitPoints 可选，元素为 Canvas 像素中心 {x, y}，
// 只用于控制命中闪光。
function drawPiercingLance(ctx, fromX, fromY, toX, toY, progress,
                           trailWidth, hitPoints) {
    if (!ctx) return
    ctx.save()
    try {
        var p = easeOutCubic(progress)
        var headX = lerp(fromX, toX, p)
        var headY = lerp(fromY, toY, p)
        var width = Math.max(2, Number(trailWidth) || 8)
        var dx = toX - fromX
        var dy = toY - fromY
        var length = Math.max(0.001, Math.sqrt(dx * dx + dy * dy))
        var normalX = -dy / length
        var normalY = dx / length

        ctx.lineCap = "round"
        ctx.shadowColor = "#5fe5ff"
        ctx.shadowBlur = width * 1.4
        ctx.globalAlpha = 0.46 + 0.40 * (1 - clamp01(progress))
        ctx.strokeStyle = "#eaf4fa"
        ctx.lineWidth = width
        ctx.beginPath()
        ctx.moveTo(fromX, fromY)
        ctx.lineTo(headX, headY)
        ctx.stroke()

        ctx.shadowBlur = width * 0.65
        ctx.globalAlpha = 0.92
        ctx.strokeStyle = "#5fe5ff"
        ctx.lineWidth = Math.max(1, width * 0.34)
        ctx.beginPath()
        ctx.moveTo(fromX, fromY)
        ctx.lineTo(headX, headY)
        ctx.stroke()

        // 小型枪尖能强化方向感，同时不会把伤害路径扩大到实际一格通道之外。
        var pointLength = width * 1.55
        var pointHalfWidth = width * 0.62
        ctx.fillStyle = "#eaf4fa"
        ctx.beginPath()
        ctx.moveTo(headX, headY)
        ctx.lineTo(headX - dx / length * pointLength + normalX * pointHalfWidth,
                   headY - dy / length * pointLength + normalY * pointHalfWidth)
        ctx.lineTo(headX - dx / length * pointLength - normalX * pointHalfWidth,
                   headY - dy / length * pointLength - normalY * pointHalfWidth)
        ctx.closePath()
        ctx.fill()

        var points = hitPoints || []
        for (var i = 0; i < points.length; ++i) {
            var pointProgress = clamp01(p * points.length - i)
            if (pointProgress <= 0) continue
            var pulse = Math.sin(pointProgress * Math.PI)
            drawImpactCrossUnsafe(ctx, points[i].x, points[i].y,
                                  width * (0.7 + pulse), pulse,
                                  "#ffffff", "#5fe5ff")
        }
    } finally {
        ctx.restore()
    }
}

// 反击/报复技能提示：绘制一次短暂的局部护盾闪光。这里刻意保持轻量，
// 因为同一表现帧内可能有多个敌人同时攻击。
function drawRetributionFlash(ctx, playerX, playerY, progress, effectRadius) {
    if (!ctx) return
    ctx.save()
    try {
        var p = clamp01(progress)
        var radius = Math.max(3, Number(effectRadius) || 18)
        var pulse = Math.sin(p * Math.PI)
        var expansion = easeOutCubic(p)
        ctx.lineCap = "round"
        ctx.globalAlpha = pulse
        ctx.strokeStyle = "#ffffff"
        ctx.lineWidth = Math.max(2, radius * 0.14)
        ctx.beginPath()
        ctx.arc(playerX, playerY, radius * (0.52 + expansion * 0.38),
                0, Math.PI * 2)
        ctx.stroke()

        ctx.globalAlpha = pulse * 0.72
        ctx.strokeStyle = "#d9b866"
        ctx.lineWidth = Math.max(1.2, radius * 0.08)
        ctx.beginPath()
        ctx.arc(playerX, playerY, radius * (0.82 + expansion * 0.52),
                0, Math.PI * 2)
        ctx.stroke()
    } finally {
        ctx.restore()
    }
}

function drawGroundEllipseUnsafe(ctx, centerX, centerY, radiusX, radiusY,
                                 fillStyle, alpha) {
    ctx.save()
    ctx.translate(centerX, centerY)
    ctx.scale(1, radiusY / Math.max(0.001, radiusX))
    ctx.globalAlpha = clamp01(alpha)
    ctx.fillStyle = fillStyle
    ctx.beginPath()
    ctx.arc(0, 0, radiusX, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
}

function drawFlashBombBodyUnsafe(ctx, x, y, radius, rotation, pulse) {
    ctx.save()
    ctx.translate(x, y)
    ctx.rotate(rotation)
    ctx.shadowColor = "#5fe5ff"
    ctx.shadowBlur = radius * (0.45 + pulse * 0.55)

    ctx.fillStyle = "#101b29"
    ctx.strokeStyle = "#eaf4fa"
    ctx.lineWidth = Math.max(1.5, radius * 0.16)
    ctx.beginPath()
    ctx.arc(0, 0, radius, 0, Math.PI * 2)
    ctx.fill()
    ctx.stroke()

    ctx.strokeStyle = "#5fe5ff"
    ctx.lineWidth = Math.max(1.2, radius * 0.13)
    ctx.beginPath()
    ctx.arc(0, 0, radius * 0.62, -Math.PI * 0.72, Math.PI * 0.10)
    ctx.stroke()
    ctx.beginPath()
    ctx.arc(0, 0, radius * 0.62, Math.PI * 0.28, Math.PI * 1.10)
    ctx.stroke()

    ctx.fillStyle = "#ffffff"
    ctx.globalAlpha = 0.72 + pulse * 0.28
    ctx.beginPath()
    ctx.arc(-radius * 0.26, -radius * 0.30, radius * 0.16, 0, Math.PI * 2)
    ctx.fill()
    ctx.restore()
}

// 六帧运行时条带约定：0..2 为飞行，3 为落地冲击，4..5 为地面蓄力。
// 按比例回退的逻辑让非六帧条带也能继续使用。
function flashBombSpriteFrame(progress, stripFrameCount) {
    var p = clamp01(progress)
    var count = Math.max(1, Math.floor(stripFrameCount || 6))
    if (count === 1) return 0

    var reservedGroundFrames = Math.min(3, count - 1)
    var flightFrameCount = Math.max(1, count - reservedGroundFrames)
    if (p < FLASH_BOMB_FLIGHT_FRACTION) {
        var flightProgress = clamp01(p / FLASH_BOMB_FLIGHT_FRACTION)
        return Math.min(flightFrameCount - 1,
                        Math.floor(flightProgress * flightFrameCount))
    }

    var landingFrame = flightFrameCount
    var chargeFrameStart = Math.min(count - 1, landingFrame + 1)
    var chargeFrameCount = count - chargeFrameStart
    var groundProgress = clamp01((p - FLASH_BOMB_FLIGHT_FRACTION)
                                 / (1 - FLASH_BOMB_FLIGHT_FRACTION))
    if (groundProgress < 0.22 || chargeFrameCount <= 0) return landingFrame

    var chargeProgress = clamp01((groundProgress - 0.22) / 0.78)
    return Math.min(count - 1,
                    chargeFrameStart + Math.floor(chargeProgress * chargeFrameCount))
}

function drawFlashBombSpriteUnsafe(ctx, source, frame, stripFrameCount,
                                   x, y, drawSize, rotation,
                                   scaleX, scaleY, opacity) {
    var count = Math.max(1, Math.floor(stripFrameCount || 6))
    var sampledFrame = Math.max(0, Math.min(count - 1, Math.floor(frame || 0)))
    var size = Math.max(1, Number(drawSize) || 1)
    ctx.save()
    ctx.translate(x, y)
    ctx.rotate(Number(rotation) || 0)
    ctx.scale(Number(scaleX) || 1, Number(scaleY) || 1)
    ctx.globalAlpha = opacity === undefined ? 1 : clamp01(opacity)
    ctx.imageSmoothingEnabled = false
    ctx.drawImage(source,
                  sampledFrame * DIRECTIONAL_CELL_SIZE, 0,
                  DIRECTIONAL_CELL_SIZE, DIRECTIONAL_CELL_SIZE,
                  -size * 0.5, -size * 0.5, size, size)
    ctx.restore()
}

// 独立的蓝色闪光炸弹对象。bomb 使用 Canvas 像素字段：
// { startX, startY, targetX, targetY, arcHeight?, rotationTurns?, stationary? }。
// progress 覆盖完整的 650 毫秒引信：前 420 毫秒飞行，之后蓄力。
// source 和 stripFrameCount 为兼容旧调用而保留。source 是单行 192 像素单元条带（通常六帧）；
// 传入时只负责炸弹主体，Canvas 仍只叠加轻微光晕。
function drawFlashBomb(ctx, bomb, progress, tileSize, source, stripFrameCount) {
    if (!ctx || !bomb) return
    ctx.save()
    try {
        var p = clamp01(progress)
        var size = Math.max(8, Number(tileSize) || 32)
        var radius = Math.max(4, size * 0.17)
        var startX = Number(bomb.startX) || 0
        var startY = Number(bomb.startY) || 0
        var targetX = Number(bomb.targetX) || 0
        var targetY = Number(bomb.targetY) || 0
        var arcHeight = Number(bomb.arcHeight) || size * 1.15
        var turns = bomb.rotationTurns === undefined ? 1.1 : Number(bomb.rotationTurns)
        var stationary = bomb.stationary === true
        var frameCount = Math.max(1, Math.floor(stripFrameCount || 6))
        var spriteFrame = flashBombSpriteFrame(p, frameCount)
        var hasSpriteBody = source !== undefined && source !== null && source !== ""
        var flightProgress = clamp01(p / FLASH_BOMB_FLIGHT_FRACTION)
        var chargeProgress = clamp01((p - FLASH_BOMB_FLIGHT_FRACTION)
                                     / (1 - FLASH_BOMB_FLIGHT_FRACTION))

        drawGroundEllipseUnsafe(ctx, targetX, targetY + size * 0.18,
                                radius * (0.72 + flightProgress * 0.42),
                                radius * 0.35, "#07111d",
                                0.18 + flightProgress * 0.34)

        if (p < FLASH_BOMB_FLIGHT_FRACTION) {
            var flightEase = easeOutCubic(flightProgress)
            var x = stationary ? targetX : lerp(startX, targetX, flightEase)
            var baselineY = stationary ? targetY : lerp(startY, targetY, flightEase)
            var y = stationary ? targetY
                : baselineY - Math.sin(flightProgress * Math.PI) * arcHeight
            var pulse = 0.35 + Math.sin(flightProgress * Math.PI * 5) * 0.15

            if (!stationary) {
                ctx.globalAlpha = 0.24 + flightProgress * 0.30
                ctx.strokeStyle = "#5fe5ff"
                ctx.lineWidth = Math.max(1, radius * 0.22)
                ctx.beginPath()
                ctx.moveTo(lerp(startX, targetX, Math.max(0, flightEase - 0.15)),
                           lerp(startY, targetY, Math.max(0, flightEase - 0.15))
                           - Math.sin(Math.max(0, flightProgress - 0.15) * Math.PI)
                             * arcHeight)
                ctx.lineTo(x, y)
                ctx.stroke()
                ctx.globalAlpha = 1
            }
            var flightRotation = stationary ? flightProgress * Math.PI * 0.18
                : flightProgress * Math.PI * 2 * turns
            if (hasSpriteBody) {
                ctx.globalAlpha = 0.24 + pulse * 0.22
                ctx.fillStyle = "#5fe5ff"
                ctx.beginPath()
                ctx.arc(x, y, radius * (0.92 + pulse * 0.16), 0, Math.PI * 2)
                ctx.fill()
                ctx.globalAlpha = 1
                drawFlashBombSpriteUnsafe(ctx, source, spriteFrame, frameCount,
                                          x, y, size * 0.72, flightRotation,
                                          1, 1, 1)
            } else {
                drawFlashBombBodyUnsafe(ctx, x, y, radius,
                                        flightRotation, pulse)
            }
        } else {
            var pulseWave = 0.5 + 0.5 * Math.sin(chargeProgress * Math.PI * 8)
            var ringRadius = radius * (1.25 + chargeProgress * 2.4)
            ctx.globalAlpha = (1 - chargeProgress) * 0.52
            ctx.strokeStyle = "#5fe5ff"
            ctx.lineWidth = Math.max(1, radius * 0.12)
            ctx.beginPath()
            ctx.arc(targetX, targetY, ringRadius, 0, Math.PI * 2)
            ctx.stroke()
            ctx.globalAlpha = 1
            var chargeRotation = chargeProgress * Math.PI * 0.22
            if (hasSpriteBody) {
                var landingProgress = clamp01(chargeProgress / 0.22)
                var landingPulse = Math.sin(landingProgress * Math.PI)
                var chargeScale = 1 + chargeProgress * 0.07 + pulseWave * 0.035
                var spriteScaleX = chargeScale + landingPulse * 0.10
                var spriteScaleY = chargeScale - landingPulse * 0.10
                ctx.globalAlpha = 0.20 + pulseWave * 0.18
                ctx.fillStyle = "#5fe5ff"
                ctx.beginPath()
                ctx.arc(targetX, targetY, radius * (0.94 + pulseWave * 0.18),
                        0, Math.PI * 2)
                ctx.fill()
                ctx.globalAlpha = 1
                drawFlashBombSpriteUnsafe(ctx, source, spriteFrame, frameCount,
                                          targetX, targetY, size * 0.72,
                                          chargeRotation,
                                          spriteScaleX, spriteScaleY, 1)
            } else {
                drawFlashBombBodyUnsafe(ctx, targetX, targetY, radius,
                                        chargeRotation, pulseWave)
            }

            var sparkCount = 4
            for (var i = 0; i < sparkCount; ++i) {
                var angle = i * Math.PI * 0.5 + chargeProgress * Math.PI
                var sparkDistance = radius * (1.35 + pulseWave * 0.55)
                ctx.globalAlpha = 0.48 + pulseWave * 0.42
                ctx.fillStyle = i % 2 === 0 ? "#ffffff" : "#5fe5ff"
                ctx.fillRect(targetX + Math.cos(angle) * sparkDistance - 1,
                             targetY + Math.sin(angle) * sparkDistance - 1,
                             2, 2)
            }
        }
    } finally {
        ctx.restore()
    }
}

function normalizedRange(range) {
    return Math.max(0, Math.floor(Number(range) || 0))
}

function appendManhattanCellsUnsafe(ctx, centerX, centerY, range, tileSize) {
    var radius = normalizedRange(range)
    var size = Math.max(1, Number(tileSize) || 1)
    for (var dy = -radius; dy <= radius; ++dy) {
        var remaining = radius - Math.abs(dy)
        for (var dx = -remaining; dx <= remaining; ++dx) {
            ctx.rect(centerX + dx * size - size * 0.5,
                     centerY + dy * size - size * 0.5,
                     size, size)
        }
    }
}

function manhattanContains(dx, dy, range) {
    return Math.abs(dx) + Math.abs(dy) <= normalizedRange(range)
}

function strokeManhattanBoundaryUnsafe(ctx, centerX, centerY, range, tileSize) {
    var radius = normalizedRange(range)
    var size = Math.max(1, Number(tileSize) || 1)
    var half = size * 0.5
    ctx.beginPath()
    for (var dy = -radius; dy <= radius; ++dy) {
        var remaining = radius - Math.abs(dy)
        for (var dx = -remaining; dx <= remaining; ++dx) {
            var left = centerX + dx * size - half
            var top = centerY + dy * size - half
            var right = left + size
            var bottom = top + size
            if (!manhattanContains(dx - 1, dy, radius)) {
                ctx.moveTo(left, top)
                ctx.lineTo(left, bottom)
            }
            if (!manhattanContains(dx + 1, dy, radius)) {
                ctx.moveTo(right, top)
                ctx.lineTo(right, bottom)
            }
            if (!manhattanContains(dx, dy - 1, radius)) {
                ctx.moveTo(left, top)
                ctx.lineTo(right, top)
            }
            if (!manhattanContains(dx, dy + 1, radius)) {
                ctx.moveTo(left, bottom)
                ctx.lineTo(right, bottom)
            }
        }
    }
    ctx.stroke()
}

// 精确预警实际伤害格。centerX/centerY 是权威爆炸中心格在 Canvas 中的像素中心。
function drawManhattanTelegraph(ctx, centerX, centerY, range, tileSize,
                                progress, opacity) {
    if (!ctx) return
    ctx.save()
    try {
        var p = clamp01(progress)
        var baseAlpha = opacity === undefined ? 1 : clamp01(opacity)
        var pulse = 0.5 + 0.5 * Math.sin(p * Math.PI * 6)
        ctx.globalAlpha = baseAlpha * (0.12 + pulse * 0.10)
        ctx.fillStyle = "#5fe5ff"
        ctx.beginPath()
        appendManhattanCellsUnsafe(ctx, centerX, centerY, range, tileSize)
        ctx.fill()

        ctx.globalAlpha = baseAlpha * (0.58 + pulse * 0.34)
        ctx.strokeStyle = "#b9f5ff"
        ctx.lineWidth = Math.max(1, tileSize * 0.045)
        strokeManhattanBoundaryUnsafe(ctx, centerX, centerY, range, tileSize)

        // 每格的角标能明确表现这是基于网格的伤害几何。
        var radius = normalizedRange(range)
        var mark = Math.max(2, tileSize * 0.13)
        ctx.strokeStyle = "#5fe5ff"
        ctx.lineWidth = Math.max(1, tileSize * 0.028)
        ctx.globalAlpha = baseAlpha * (0.25 + pulse * 0.34)
        for (var dy = -radius; dy <= radius; ++dy) {
            var remaining = radius - Math.abs(dy)
            for (var dx = -remaining; dx <= remaining; ++dx) {
                var left = centerX + dx * tileSize - tileSize * 0.5
                var top = centerY + dy * tileSize - tileSize * 0.5
                ctx.beginPath()
                ctx.moveTo(left, top + mark)
                ctx.lineTo(left, top)
                ctx.lineTo(left + mark, top)
                ctx.stroke()
            }
        }
    } finally {
        ctx.restore()
    }
}

function appendZigzag(ctx, startX, startY, endX, endY, amplitude, seed, connect) {
    var dx = endX - startX
    var dy = endY - startY
    var length = Math.max(0.001, Math.sqrt(dx * dx + dy * dy))
    var normalX = -dy / length
    var normalY = dx / length
    if (connect) ctx.lineTo(startX, startY)
    else ctx.moveTo(startX, startY)
    for (var i = 1; i < 4; ++i) {
        var progress = i / 4
        var side = (i % 2 === 0 ? -1 : 1)
        var jitter = amplitude * side * (0.72 +
            0.16 * Math.sin(seed * 1.7 + i * 2.1))
        ctx.lineTo(startX + dx * progress + normalX * jitter,
                   startY + dy * progress + normalY * jitter)
    }
    ctx.lineTo(endX, endY)
}

function drawEffectStripFrame(ctx, source, frame, frameCount, cellSize,
                              centerX, centerY, drawSize, opacity) {
    if (!ctx || !source) return
    var count = Math.max(1, Math.floor(frameCount || 1))
    var cell = Math.max(1, Number(cellSize) || 1)
    var size = Math.max(1, Number(drawSize) || cell)
    var index = Math.max(0, Math.min(count - 1, Math.floor(frame || 0)))
    ctx.save()
    try {
        ctx.imageSmoothingEnabled = false
        ctx.globalAlpha = opacity === undefined ? 1 : clamp01(opacity)
        ctx.drawImage(source, index * cell, 0, cell, cell,
                      centerX - size * 0.5, centerY - size * 0.5,
                      size, size)
    } finally {
        ctx.restore()
    }
}

// 进化后的闪光炸弹爆炸效果为每个中心使用固定数量的路径，
// 绘制成本不会随解锁范围的平方增长。
function drawManhattanDetonationBatch(ctx, centers, range, tileSize,
                                      progress, opacity) {
    if (!ctx || !centers || centers.length === 0) return
    ctx.save()
    try {
        var p = clamp01(progress)
        var baseAlpha = opacity === undefined ? 1 : clamp01(opacity)
        var radius = normalizedRange(range)
        var size = Math.max(1, Number(tileSize) || 1)
        var centerCount = Math.min(centers.length, 5)
        var eased = easeOutCubic(p)
        var visualRadius = size * (radius + 0.58) * (0.82 + eased * 0.18)
        var fade = baseAlpha * (1 - p * 0.82)

        // 每个权威爆炸中心绘制一个半透明菱形，让受影响区域清晰可读，
        // 无需裁剪并重绘每一个格子。
        ctx.beginPath()
        for (var c = 0; c < centerCount; ++c) {
            var areaCenter = centers[c]
            ctx.moveTo(areaCenter.x, areaCenter.y - visualRadius)
            ctx.lineTo(areaCenter.x + visualRadius, areaCenter.y)
            ctx.lineTo(areaCenter.x, areaCenter.y + visualRadius)
            ctx.lineTo(areaCenter.x - visualRadius, areaCenter.y)
            ctx.closePath()
        }
        ctx.globalAlpha = fade * 0.13
        ctx.fillStyle = "#36cdec"
        ctx.fill()
        ctx.globalAlpha = fade * 0.58
        ctx.strokeStyle = "#8cecff"
        ctx.lineWidth = Math.max(1.25, size * 0.045)
        ctx.stroke()

        // 每个中心六条短分支加四条中心连接线，既足够表现连通爆炸，成本也保持常数。
        var branchLength = visualRadius * (0.54 + p * 0.16)
        var diagonalLength = branchLength * 0.72
        ctx.lineCap = "round"
        ctx.lineJoin = "round"
        ctx.globalAlpha = fade
        ctx.strokeStyle = "#72e8ff"
        ctx.lineWidth = Math.max(1.25, size * 0.052)
        ctx.beginPath()
        for (var centerIndex = 0; centerIndex < centerCount; ++centerIndex) {
            var center = centers[centerIndex]
            var amplitude = size * 0.09 * (1 - p * 0.32)
            appendZigzag(ctx, center.x - branchLength, center.y,
                         center.x + branchLength, center.y,
                         amplitude, 17 + centerIndex * 11, false)
            appendZigzag(ctx, center.x, center.y - branchLength,
                         center.x, center.y + branchLength,
                         amplitude, 23 + centerIndex * 13, false)
            appendZigzag(ctx, center.x - diagonalLength, center.y - diagonalLength,
                         center.x + diagonalLength, center.y + diagonalLength,
                         amplitude * 0.72, 31 + centerIndex * 7, false)
            appendZigzag(ctx, center.x - diagonalLength, center.y + diagonalLength,
                         center.x + diagonalLength, center.y - diagonalLength,
                         amplitude * 0.72, 37 + centerIndex * 5, false)
        }
        ctx.stroke()

        if (centerCount > 1) {
            ctx.globalAlpha = fade * 0.72
            ctx.strokeStyle = "#c7f7ff"
            ctx.lineWidth = Math.max(1, size * 0.035)
            ctx.beginPath()
            for (var linkIndex = 1; linkIndex < centerCount; ++linkIndex) {
                appendZigzag(ctx, centers[0].x, centers[0].y,
                             centers[linkIndex].x, centers[linkIndex].y,
                             size * 0.08, 47 + linkIndex * 19, false)
            }
            ctx.stroke()
        }
    } finally {
        ctx.restore()
    }
}

function drawBossEntry(ctx, source, progress, centerX, centerY, tileSize, opacity) {
    var p = clamp01(progress)
    drawEffectStripFrame(ctx, source, animationFrame(p, 8, false), 8, 192,
                         centerX, centerY, Math.max(1, Number(tileSize) || 1) * 6,
                         (opacity === undefined ? 1 : opacity) * (0.35 + p * 0.65))
}

function drawStoneBreak(ctx, source, progress, centerX, centerY, tileSize, opacity) {
    var p = clamp01(progress)
    drawEffectStripFrame(ctx, source, animationFrame(p, 6, false), 6, 128,
                         centerX, centerY, Math.max(1, Number(tileSize) || 1) * 1.8,
                         (opacity === undefined ? 1 : opacity) * (1 - p * 0.12))
}

// Boss 范围攻击：持续的半透明地面区域，加一次独立冲击波和数量有界、可重复的泥土细节。
function drawBossSeismicWave(ctx, centerX, centerY, tileSize, footprintSize,
                             radiusCells, progress, opacity) {
    if (!ctx) return
    ctx.save()
    try {
        var p = clamp01(progress)
        var baseAlpha = opacity === undefined ? 1 : clamp01(opacity)
        var size = Math.max(1, Number(tileSize) || 1)
        var footprint = Math.max(1, Number(footprintSize) || 3)
        var radius = Math.max(1, Number(radiusCells) || 1)
        var ease = easeOutCubic(p)
        var baseRadius = size * footprint * 0.48
        var travel = size * (radius + 0.65) * ease
        var waveRadius = baseRadius + travel
        var fade = baseAlpha * (0.78 - p * 0.34)
        var fieldRadius = size * (radius + 0.48)
        var pulse = 0.5 + 0.5 * Math.sin(p * Math.PI * 8)

        ctx.lineCap = "round"
        ctx.lineJoin = "round"

        ctx.globalAlpha = baseAlpha * (0.14 + pulse * 0.055)
        ctx.fillStyle = "#a9532f"
        ctx.beginPath()
        ctx.arc(centerX, centerY, fieldRadius, 0, Math.PI * 2)
        ctx.fill()

        ctx.globalAlpha = baseAlpha * (0.58 + pulse * 0.18)
        ctx.strokeStyle = "#efbd70"
        ctx.lineWidth = Math.max(2, size * 0.065)
        ctx.beginPath()
        ctx.arc(centerX, centerY, fieldRadius, 0, Math.PI * 2)
        ctx.stroke()

        // 稀疏的内嵌泥点避免填充区域看起来像扁平 UI 圆形，数量不随攻击尺寸变化。
        ctx.fillStyle = "#73452d"
        ctx.globalAlpha = baseAlpha * 0.34
        for (var mark = 0; mark < 18; ++mark) {
            var markAngle = mark * 2.3999632297
            var markRadius = fieldRadius * (0.22 + (mark % 6) * 0.115)
            var markX = centerX + Math.cos(markAngle) * markRadius
            var markY = centerY + Math.sin(markAngle) * markRadius
            var markSize = Math.max(1.5, size * (0.035 + (mark % 3) * 0.012))
            ctx.fillRect(markX - markSize, markY - markSize * 0.35,
                         markSize * 2, markSize * 0.7)
        }

        ctx.strokeStyle = "#e4a957"
        ctx.lineWidth = Math.max(2, size * 0.075)
        ctx.globalAlpha = fade
        ctx.beginPath()
        var arcStart = -Math.PI * 0.84 + p * 0.22
        var arcSpan = Math.PI * (0.22 + 0.08 * (1 - p))
        for (var arc = 0; arc < 3; ++arc) {
            var segmentStart = arcStart + arc * Math.PI * 2 / 3
            ctx.arc(centerX, centerY, waveRadius,
                    segmentStart, segmentStart + arcSpan)
        }
        ctx.stroke()

        // 泥土碎片从同一个地面中心向上、向外弧线飞散。
        var shardCount = 14
        for (var shard = 0; shard < shardCount; ++shard) {
            var shardPhase = (shard * 0.61803398875) % 1
            var shardStart = size * footprint * (0.18 + shardPhase * 0.24)
            var shardDistance = shardStart + travel * (0.56 + (shard % 4) * 0.11)
            var shardAngle = shard * Math.PI * 2 / shardCount + 0.16
            var lift = Math.sin(Math.min(1, p * 1.18) * Math.PI) * size
                * (0.22 + (shard % 3) * 0.10)
            var shardX = centerX + Math.cos(shardAngle) * shardDistance
            var shardY = centerY + Math.sin(shardAngle) * shardDistance - lift
            var shardSize = Math.max(2, size * (0.045 + (shard % 3) * 0.018))
            ctx.globalAlpha = baseAlpha * (1 - p * 0.64) * (0.56 + (shard % 2) * 0.18)
            ctx.fillStyle = shard % 3 === 0 ? "#e1ac67"
                : (shard % 3 === 1 ? "#9b653a" : "#65422c")
            ctx.save()
            ctx.translate(shardX, shardY)
            ctx.rotate(shardAngle + p * 1.8)
            ctx.fillRect(-shardSize * 0.55, -shardSize * 0.32,
                         shardSize * 1.1, shardSize * 0.64)
            ctx.restore()
        }
    } finally {
        ctx.restore()
    }
}
