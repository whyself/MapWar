import QtQuick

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
    required property var thornsEffects
    required property var thornsBursts
    required property var retributionFlashes
    required property var bossAttackWarnings
    required property real renderCameraX
    required property real renderCameraY

    signal moveRequested(string direction)
    signal dashRequested(string direction)

    property bool dashModifierHeld: false
    property string heldDirection: ""
    property bool upHeld: false
    property bool downHeld: false
    property bool leftHeld: false
    property bool rightHeld: false

    focus: true

    function requestPaint() {
        canvas.requestPaint()
    }

    function directionForKey(key) {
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

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const viewStartX = scene.renderCameraX - scene.columns / 2
            const viewStartY = scene.renderCameraY - scene.rows / 2

            for (let i = 0; i < scene.tiles.length; ++i) {
                const tile = scene.tiles[i]
                const x = (tile.worldX - viewStartX) * scene.tileSize
                const y = (tile.worldY - viewStartY) * scene.tileSize
                ctx.fillStyle = tile.type === "floor" ? "#4f8f46" : "#686d70"
                ctx.fillRect(x, y, scene.tileSize, scene.tileSize)
                ctx.strokeStyle = "rgba(0, 0, 0, 0.18)"
                ctx.strokeRect(x, y, scene.tileSize, scene.tileSize)
            }

            for (let w = 0; w < scene.bossAttackWarnings.length; ++w) {
                const warning = scene.bossAttackWarnings[w]
                const x = (warning.worldX - viewStartX) * scene.tileSize
                const y = (warning.worldY - viewStartY) * scene.tileSize
                ctx.fillStyle = "rgba(255, 55, 45, 0.38)"
                ctx.fillRect(x, y, scene.tileSize, scene.tileSize)
            }

            for (let e = 0; e < scene.explosionEffects.length; ++e) {
                const effect = scene.explosionEffects[e]
                const progress = 1 - Math.max(0, effect.ttl / 360)
                const centerX = (effect.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (effect.worldY + 0.5 - viewStartY) * scene.tileSize
                const radius = (effect.range + 0.4 + progress * 0.7) * scene.tileSize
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

            for (const dashId in scene.dashEffects) {
                const dashTrail = scene.dashEffects[dashId]
                const duration = dashTrail.duration || 250
                const progress = 1 - Math.max(0, dashTrail.ttl / duration)
                const eased = 1 - Math.pow(1 - progress, 3)
                const startX = (dashTrail.fromX + 0.5 - viewStartX) * scene.tileSize
                const startY = (dashTrail.fromY + 0.5 - viewStartY) * scene.tileSize
                const headWorldX = dashTrail.fromX + (dashTrail.toX - dashTrail.fromX) * eased
                const headWorldY = dashTrail.fromY + (dashTrail.toY - dashTrail.fromY) * eased
                const headX = (headWorldX + 0.5 - viewStartX) * scene.tileSize
                const headY = (headWorldY + 0.5 - viewStartY) * scene.tileSize
                ctx.globalAlpha = Math.max(0, dashTrail.ttl / duration) * 0.48
                ctx.strokeStyle = dashTrail.hitEnemy ? "#fff0a8" : "#8ecbff"
                ctx.lineWidth = scene.tileSize * 0.34
                ctx.lineCap = "round"
                ctx.beginPath()
                ctx.moveTo(startX, startY)
                ctx.lineTo(headX, headY)
                ctx.stroke()
                ctx.lineCap = "butt"
                ctx.globalAlpha = 1
            }

            for (let j = 0; j < scene.renderedUnits.length; ++j) {
                const unit = scene.renderedUnits[j]
                const attack = scene.attackOffsets[unit.id]
                const hit = scene.hitEffects[unit.id]
                const dash = scene.dashEffects[unit.id]
                const thorn = scene.thornsEffects[unit.id]
                const attackProgress = attack ? Math.max(0, attack.ttl / 140) : 0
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
                const unitX = (displayX + leanX - viewStartX - (footprint - 1) / 2) * scene.tileSize
                const unitY = (displayY + leanY - viewStartY - (footprint - 1) / 2) * scene.tileSize
                const horizontalLean = Math.abs(leanX) > Math.abs(leanY)
                const stretch = attack ? Math.sin(attackProgress * Math.PI) * 4 : 0
                const poisoned = unit.type === "enemy" && unit.poisonRemainingMs > 0
                const elite = unit.type === "enemy" && unit.elite
                const poisonPulse = poisoned ? (0.45 + 0.35 * Math.sin(Date.now() / 90)) : 0
                const inset = hit ? 2 : 4
                const width = scene.tileSize * footprint - inset * 2 + (horizontalLean ? stretch : -stretch * 0.5)
                const height = scene.tileSize * footprint - inset * 2 + (!horizontalLean ? stretch : -stretch * 0.5)

                if (poisoned) {
                    ctx.globalAlpha = poisonPulse
                    ctx.fillStyle = "#b362ff"
                    ctx.fillRect(unitX + 1, unitY + 1, scene.tileSize - 2, scene.tileSize - 2)
                    ctx.globalAlpha = 1
                }

                ctx.fillStyle = poisoned ? "#8e44ad"
                    : (hit ? "#f4f0df" : (unit.type === "player" ? "#2f80ed"
                       : (unit.type === "ally" ? "#32b9c7" : (unit.type === "boss" ? "#7d2235"
                          : (elite ? "#d9822b" : "#d64545")))))
                ctx.fillRect(unitX + inset, unitY + inset, width, height)

                if (thorn) {
                    ctx.strokeStyle = "#7df58b"
                    ctx.lineWidth = 3
                    ctx.strokeRect(unitX + 2, unitY + 2, scene.tileSize - 4, scene.tileSize - 4)
                }

                if (unit.type === "enemy" || unit.type === "boss" || unit.type === "ally") {
                    const hpRatio = Math.max(0, Math.min(1, unit.hp / Math.max(1, unit.maxHp)))
                    ctx.fillStyle = "rgba(0, 0, 0, 0.55)"
                    ctx.fillRect(unitX + 2, unitY - 7, scene.tileSize * footprint - 4, 4)
                    ctx.fillStyle = hpRatio > 0.45 ? "#71e57f" : "#ff725f"
                    ctx.fillRect(unitX + 2, unitY - 7, (scene.tileSize * footprint - 4) * hpRatio, 4)
                    ctx.fillStyle = "#ffffff"
                    ctx.font = "11px sans-serif"
                    ctx.fillText((elite ? "精英 Lv." : "Lv.") + unit.level, unitX + 3, unitY - 10)
                    if (poisoned) {
                        ctx.fillStyle = "#d7a4ff"
                        ctx.fillText("毒 " + unit.poisonDps + "/秒", unitX + 4,
                                     unitY + scene.tileSize + 10)
                    }
                }
            }

            for (let b = 0; b < scene.thornsBursts.length; ++b) {
                const burst = scene.thornsBursts[b]
                const alpha = Math.max(0, burst.ttl / 260)
                const x1 = (burst.fromX + 0.5 - viewStartX) * scene.tileSize
                const y1 = (burst.fromY + 0.5 - viewStartY) * scene.tileSize
                const x2 = (burst.toX + 0.5 - viewStartX) * scene.tileSize
                const y2 = (burst.toY + 0.5 - viewStartY) * scene.tileSize
                ctx.globalAlpha = alpha
                ctx.strokeStyle = "#72ff88"
                ctx.lineWidth = 3
                ctx.beginPath()
                ctx.moveTo(x1, y1)
                ctx.lineTo(x2, y2)
                ctx.stroke()
                ctx.globalAlpha = 1
            }

            for (let r = 0; r < scene.retributionFlashes.length; ++r) {
                const flash = scene.retributionFlashes[r]
                const duration = flash.duration || 180
                const alpha = Math.max(0, flash.ttl / duration)
                const progress = 1 - alpha
                const centerX = (flash.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (flash.worldY + 0.5 - viewStartY) * scene.tileSize
                const radius = scene.tileSize * (0.56 + progress * 0.55)
                ctx.globalAlpha = alpha * 0.58
                ctx.fillStyle = "#ffffff"
                ctx.beginPath()
                ctx.arc(centerX, centerY, radius * 0.72, 0, Math.PI * 2)
                ctx.fill()
                ctx.globalAlpha = alpha
                ctx.strokeStyle = "#ffffff"
                ctx.lineWidth = 5 - progress * 2
                ctx.beginPath()
                ctx.arc(centerX, centerY, radius, 0, Math.PI * 2)
                ctx.stroke()
                ctx.globalAlpha = 1
            }

            for (const deathId in scene.deathEffects) {
                const dead = scene.deathEffects[deathId]
                const progress = 1 - Math.max(0, dead.ttl / 260)
                const centerX = (dead.worldX + 0.5 - viewStartX) * scene.tileSize
                const centerY = (dead.worldY + 0.5 - viewStartY) * scene.tileSize
                const alpha = Math.max(0, dead.ttl / 260)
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
