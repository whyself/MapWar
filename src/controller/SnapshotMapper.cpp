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
    for (const SkillCard &option : world.pendingSkillOptions()) {
        QVariantMap item;
        item[QStringLiteral("id")] = option.id;
        item[QStringLiteral("isEvolution")] = option.isEvolution;
        switch (option.effect) {
        case CardEffect::UnlockLifesteal: item["title"] = "解锁吸血"; item["description"] = "吸血率 5%"; break;
        case CardEffect::IncreaseLifesteal: item["title"] = "强化吸血"; item["description"] = "吸血率 +5%"; break;
        case CardEffect::UnlockRetribution: item["title"] = "解锁反击"; item["description"] = "免疫一次伤害并反伤 100%"; break;
        case CardEffect::IncreaseRetribution: item["title"] = "强化反击"; item["description"] = "反伤倍率 +50%"; break;
        case CardEffect::ReduceRetributionCooldown: item["title"] = "反击充能"; item["description"] = "冷却 -1秒"; break;
        case CardEffect::UnlockPoison: item["title"] = "解锁毒素"; item["description"] = "50/秒，持续3秒"; break;
        case CardEffect::IncreasePoison: item["title"] = "强化毒素"; item["description"] = "毒伤 +25/秒"; break;
        case CardEffect::UnlockExplosion: item["title"] = "解锁爆炸"; item["description"] = "2倍攻击力"; break;
        case CardEffect::IncreaseExplosionRange: item["title"] = "扩大爆炸"; item["description"] = "范围 +1"; break;
        case CardEffect::ReduceExplosionCooldown: item["title"] = "爆炸充能"; item["description"] = "冷却 -1秒"; break;
        case CardEffect::UnlockDash: item["title"] = "解锁冲刺"; item["description"] = "距离5格，2倍攻击力"; break;
        case CardEffect::ReduceDashCooldown: item["title"] = "冲刺充能"; item["description"] = "冷却 -0.5秒"; break;
        case CardEffect::EvolvePiercingLance: item["title"] = "贯穿之枪"; item["description"] = "距离10格，5倍攻击力并贯穿"; break;
        case CardEffect::EvolveArtIsExplosion: item["title"] = "爆炸就是艺术"; item["description"] = "五个爆点，5倍攻击力"; break;
        case CardEffect::EvolveReanimation: item["title"] = "秽土转生"; item["description"] = "毒杀普通敌人后转生为友军"; break;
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
