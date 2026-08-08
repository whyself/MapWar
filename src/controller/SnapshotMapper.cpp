#include "SnapshotMapper.h"

#include "model/world/GameWorld.h"

namespace {
QString directionName(Direction direction)
{
    switch (direction) {
    case Direction::Up:
        return QStringLiteral("up");
    case Direction::Down:
        return QStringLiteral("down");
    case Direction::Left:
        return QStringLiteral("left");
    case Direction::Right:
        return QStringLiteral("right");
    }
    return QStringLiteral("right");
}
}

QVariantList SnapshotMapper::visibleTiles(const GameWorld &world, int cameraX, int cameraY,
                                          int columns, int rows)
{
    QVariantList tiles;
    if (columns <= 0 || rows <= 0) {
        return tiles;
    }

    const int startX = cameraX - columns / 2;
    const int startY = cameraY - rows / 2;
    for (int screenY = 0; screenY < rows; ++screenY) {
        for (int screenX = 0; screenX < columns; ++screenX) {
            const Point worldPoint{startX + screenX, startY + screenY};
            QVariantMap tile;
            tile[QStringLiteral("screenX")] = screenX;
            tile[QStringLiteral("screenY")] = screenY;
            tile[QStringLiteral("worldX")] = worldPoint.x;
            tile[QStringLiteral("worldY")] = worldPoint.y;
            tile[QStringLiteral("type")] = world.map().tileAt(worldPoint) == TileType::Floor
                ? QStringLiteral("floor") : QStringLiteral("stone");
            tiles.append(tile);
        }
    }
    return tiles;
}

QVariantList SnapshotMapper::visibleUnits(const GameWorld &world, int cameraX, int cameraY)
{
    QVariantList units;
    const Point camera{cameraX, cameraY};

    QVariantMap player;
    player[QStringLiteral("id")] = world.player().id;
    player[QStringLiteral("type")] = QStringLiteral("player");
    player[QStringLiteral("x")] = world.player().position.x - camera.x;
    player[QStringLiteral("y")] = world.player().position.y - camera.y;
    player[QStringLiteral("worldX")] = world.player().position.x;
    player[QStringLiteral("worldY")] = world.player().position.y;
    player[QStringLiteral("hp")] = world.player().hp;
    player[QStringLiteral("maxHp")] = world.player().maxHp;
    player[QStringLiteral("level")] = world.playerLevel();
    units.append(player);

    for (const Unit &enemy : world.enemies()) {
        QVariantMap unit;
        unit[QStringLiteral("id")] = enemy.id;
        unit[QStringLiteral("type")] = QStringLiteral("enemy");
        unit[QStringLiteral("x")] = enemy.position.x - camera.x;
        unit[QStringLiteral("y")] = enemy.position.y - camera.y;
        unit[QStringLiteral("worldX")] = enemy.position.x;
        unit[QStringLiteral("worldY")] = enemy.position.y;
        unit[QStringLiteral("hp")] = enemy.hp;
        unit[QStringLiteral("maxHp")] = enemy.maxHp;
        unit[QStringLiteral("level")] = enemy.level;
        unit[QStringLiteral("poisonDps")] = enemy.poisonDps;
        unit[QStringLiteral("poisonRemainingMs")] = enemy.poisonRemainingMs;
        units.append(unit);
    }
    return units;
}

QVariantMap SnapshotMapper::combatEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto combatEvent = world.lastCombatEvent();
    if (!combatEvent.has_value()) {
        return event;
    }
    event[QStringLiteral("sequence")] = combatEvent->sequence;
    event[QStringLiteral("attackerId")] = combatEvent->attackerId;
    event[QStringLiteral("targetId")] = combatEvent->targetId;
    event[QStringLiteral("attackerWorldX")] = combatEvent->attackerPosition.x;
    event[QStringLiteral("attackerWorldY")] = combatEvent->attackerPosition.y;
    event[QStringLiteral("targetWorldX")] = combatEvent->targetPosition.x;
    event[QStringLiteral("targetWorldY")] = combatEvent->targetPosition.y;
    event[QStringLiteral("direction")] = directionName(combatEvent->direction);
    return event;
}

QVariantMap SnapshotMapper::dashEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto dashEvent = world.lastDashEvent();
    if (!dashEvent.has_value()) {
        return event;
    }
    event[QStringLiteral("sequence")] = dashEvent->sequence;
    event[QStringLiteral("unitId")] = dashEvent->unitId;
    event[QStringLiteral("startWorldX")] = dashEvent->startPosition.x;
    event[QStringLiteral("startWorldY")] = dashEvent->startPosition.y;
    event[QStringLiteral("endWorldX")] = dashEvent->endPosition.x;
    event[QStringLiteral("endWorldY")] = dashEvent->endPosition.y;
    event[QStringLiteral("hitEnemy")] = dashEvent->hitEnemy;
    event[QStringLiteral("direction")] = directionName(dashEvent->direction);
    return event;
}

QVariantMap SnapshotMapper::deathEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto deathEvent = world.lastDeathEvent();
    if (!deathEvent.has_value()) {
        return event;
    }
    event[QStringLiteral("sequence")] = deathEvent->sequence;
    event[QStringLiteral("unitId")] = deathEvent->unitId;
    event[QStringLiteral("worldX")] = deathEvent->position.x;
    event[QStringLiteral("worldY")] = deathEvent->position.y;
    return event;
}

QVariantList SnapshotMapper::skillCards(const GameWorld &world)
{
    QVariantList options;
    for (const SkillUpgradeOption &option : world.pendingSkillOptions()) {
        QVariantMap item;
        item[QStringLiteral("id")] = option.id;
        switch (option.type) {
        case SkillUpgradeType::LifeSteal:
            item[QStringLiteral("type")] = QStringLiteral("lifeSteal");
            item[QStringLiteral("title")] = world.lifeStealPercent() <= 0.0
                ? QStringLiteral("解锁吸血") : QStringLiteral("强化吸血");
            item[QStringLiteral("description")] = QStringLiteral("吸血率 +20%，最高 100%。当前 %1%。")
                .arg(static_cast<int>(world.lifeStealPercent() * 100));
            break;
        case SkillUpgradeType::Dash:
            item[QStringLiteral("type")] = QStringLiteral("dash");
            if (option.amount == 2) {
                item[QStringLiteral("title")] = QStringLiteral("异化：超频闪击");
                item[QStringLiteral("description")] = QStringLiteral("冲刺极致突破！击杀敌人 100% 重置冲刺冷却，最大距离 +1 格。");
            } else if (world.playerLevel() % 20 == 0 && !world.hasAdvancedDash()) {
                item[QStringLiteral("title")] = QStringLiteral("异化：贯穿冲刺");
                item[QStringLiteral("description")] = QStringLiteral("异化：冲刺贯穿路径内所有敌人（击杀返还50%冷却，每穿过一人伤害倍率 +0.5）。");
            } else {
                item[QStringLiteral("title")] = world.hasAdvancedDash()
                    ? QStringLiteral("强化贯穿冲刺") : QStringLiteral("强化冲刺");
                item[QStringLiteral("description")] = QStringLiteral("冷却 -0.30秒，距离最高 9 格，之后伤害倍率 +0.50。");
            }
            break;
        case SkillUpgradeType::Explosion:
            item[QStringLiteral("type")] = QStringLiteral("explosion");
            if (option.amount == 2) {
                item[QStringLiteral("title")] = QStringLiteral("异化：大崩灭");
                item[QStringLiteral("description")] = QStringLiteral("核爆坍塌！5重爆炸的波及范围均 +1，且中心点伤害倍率 +1.0。");
            } else if (world.playerLevel() % 20 == 0 && !world.hasAdvancedExplosion()) {
                item[QStringLiteral("title")] = QStringLiteral("异化：五重爆炸");
                item[QStringLiteral("description")] = QStringLiteral("异化：中心和上下左右同时产生 5 个爆炸（支持多重伤害叠加）。");
            } else {
                item[QStringLiteral("title")] = world.hasAdvancedExplosion()
                    ? QStringLiteral("强化五重爆炸") : QStringLiteral("强化爆炸");
                item[QStringLiteral("description")] = QStringLiteral("冷却 -0.50秒，范围最高 3 格，伤害倍率 +0.60。");
            }
            break;
        case SkillUpgradeType::Thorns:
            item[QStringLiteral("type")] = QStringLiteral("thorns");
            item[QStringLiteral("title")] = QStringLiteral("强化反伤");
            item[QStringLiteral("description")] = QStringLiteral("受击时反弹本次伤害的 40%，最高 200%。当前 %1%。")
                .arg(static_cast<int>(world.thornsPercent() * 100));
            break;
        case SkillUpgradeType::Poison:
            item[QStringLiteral("type")] = QStringLiteral("poison");
            item[QStringLiteral("title")] = QStringLiteral("强化毒素");
            item[QStringLiteral("description")] = QStringLiteral("命中敌人后附加 3 秒中毒，每秒伤害 +25，最高 150。当前每秒 %1。")
                .arg(world.poisonDamagePerSecond());
            break;
        }
        options.append(item);
    }
    return options;
}

QVariantMap SnapshotMapper::skillStatus(const GameWorld &world)
{
    QVariantMap status;
    status[QStringLiteral("attackPower")] = world.player().attackPower;
    status[QStringLiteral("maxHp")] = world.player().maxHp;
    status[QStringLiteral("attackCooldownMs")] = world.player().attackCooldownMs;
    status[QStringLiteral("moveCooldownMs")] = world.player().moveCooldownMs;
    status[QStringLiteral("lifeStealPercent")] = world.lifeStealPercent();
    status[QStringLiteral("dashCooldownMs")] = world.dashCooldownMs();
    status[QStringLiteral("dashCooldownRemainingMs")] = world.dashCooldownRemainingMs();
    status[QStringLiteral("dashDistance")] = world.dashDistance();
    status[QStringLiteral("dashDamageMultiplier")] = world.dashDamageMultiplier();
    status[QStringLiteral("explosionCooldownMs")] = world.explosionCooldownMs();
    status[QStringLiteral("explosionCooldownRemainingMs")] = world.explosionCooldownRemainingMs();
    status[QStringLiteral("explosionRange")] = world.explosionRange();
    status[QStringLiteral("explosionDamageMultiplier")] = world.explosionDamageMultiplier();
    status[QStringLiteral("thornsPercent")] = world.thornsPercent();
    status[QStringLiteral("poisonDamagePerSecond")] = world.poisonDamagePerSecond();
    status[QStringLiteral("advancedDash")] = world.hasAdvancedDash();
    status[QStringLiteral("advancedExplosion")] = world.hasAdvancedExplosion();
    return status;
}

QVariantMap SnapshotMapper::activeBoss(const GameWorld &)
{
    return {};
}

QVariantList SnapshotMapper::crossTelegraphs(const GameWorld &)
{
    return {};
}
