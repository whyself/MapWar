/**
 * 构造面向表现层的紧凑快照，把坐标、单位、战斗事件、技能和 Boss 状态转换成 QML 可直接使用的数据。
 */

#include "SnapshotMapper.h"

#include <algorithm>

#include "model/world/GameWorld.h"
#include "model/progression/BalanceConfig.h"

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

QVariantList flashBombCenters(const std::vector<Point> &centers)
{
    QVariantList result;
    for (const Point center : centers) {
        result.append(QVariantMap{
            {QStringLiteral("worldX"), center.x},
            {QStringLiteral("worldY"), center.y},
        });
    }
    return result;
}

QVariantList pointList(const std::vector<Point> &points)
{
    QVariantList result;
    for (const Point point : points) {
        result.append(QVariantMap{
            {QStringLiteral("worldX"), point.x},
            {QStringLiteral("worldY"), point.y},
        });
    }
    return result;
}

QString skillCategory(CardEffect effect)
{
    switch (effect) {
    case CardEffect::UnlockLifesteal:
    case CardEffect::IncreaseLifesteal:
        return QStringLiteral("汲取模块");
    case CardEffect::UnlockRetribution:
    case CardEffect::IncreaseRetribution:
    case CardEffect::ReduceRetributionCooldown:
        return QStringLiteral("反击模块");
    case CardEffect::UnlockPoison:
    case CardEffect::IncreasePoison:
        return QStringLiteral("毒素模块");
    case CardEffect::UnlockExplosion:
    case CardEffect::IncreaseExplosionRange:
    case CardEffect::ReduceExplosionCooldown:
    case CardEffect::EvolveArtIsExplosion:
        return QStringLiteral("爆破模块");
    case CardEffect::UnlockDash:
    case CardEffect::ReduceDashCooldown:
    case CardEffect::EvolvePiercingLance:
        return QStringLiteral("机动模块");
    case CardEffect::EvolveReanimation:
        return QStringLiteral("转生模块");
    }
    return QStringLiteral("战术模块");
}

QString skillAccentKey(CardEffect effect)
{
    switch (effect) {
    case CardEffect::UnlockLifesteal:
    case CardEffect::IncreaseLifesteal:
        return QStringLiteral("vitality");
    case CardEffect::UnlockRetribution:
    case CardEffect::IncreaseRetribution:
    case CardEffect::ReduceRetributionCooldown:
        return QStringLiteral("guard");
    case CardEffect::UnlockPoison:
    case CardEffect::IncreasePoison:
        return QStringLiteral("toxin");
    case CardEffect::UnlockExplosion:
    case CardEffect::IncreaseExplosionRange:
    case CardEffect::ReduceExplosionCooldown:
    case CardEffect::EvolveArtIsExplosion:
        return QStringLiteral("blast");
    case CardEffect::UnlockDash:
    case CardEffect::ReduceDashCooldown:
    case CardEffect::EvolvePiercingLance:
        return QStringLiteral("mobility");
    case CardEffect::EvolveReanimation:
        return QStringLiteral("summon");
    }
    return QStringLiteral("mobility");
}

QString skillEffectKey(CardEffect effect)
{
    switch (effect) {
    case CardEffect::UnlockLifesteal: return QStringLiteral("lifesteal-unlock");
    case CardEffect::IncreaseLifesteal: return QStringLiteral("lifesteal-power");
    case CardEffect::UnlockRetribution: return QStringLiteral("retribution-unlock");
    case CardEffect::IncreaseRetribution: return QStringLiteral("retribution-power");
    case CardEffect::ReduceRetributionCooldown: return QStringLiteral("retribution-charge");
    case CardEffect::UnlockPoison: return QStringLiteral("poison-unlock");
    case CardEffect::IncreasePoison: return QStringLiteral("poison-power");
    case CardEffect::UnlockExplosion: return QStringLiteral("explosion-unlock");
    case CardEffect::IncreaseExplosionRange: return QStringLiteral("explosion-range");
    case CardEffect::ReduceExplosionCooldown: return QStringLiteral("explosion-charge");
    case CardEffect::UnlockDash: return QStringLiteral("dash-unlock");
    case CardEffect::ReduceDashCooldown: return QStringLiteral("dash-charge");
    case CardEffect::EvolvePiercingLance: return QStringLiteral("piercing-lance");
    case CardEffect::EvolveArtIsExplosion: return QStringLiteral("art-is-explosion");
    case CardEffect::EvolveReanimation: return QStringLiteral("reanimation");
    }
    return QStringLiteral("unknown");
}
}

QVariantList SnapshotMapper::visibleTiles(const GameWorld &world, int cameraX, int cameraY,
                                          int columns, int rows)
{
    // 只序列化摄像机附近的窗口，避免把 300x300 全图频繁传给 QML。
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
    // 单位快照同时携带世界坐标和表现状态，QML 可据此插值移动并播放事件动画。
    QVariantList units;
    const Point camera{cameraX, cameraY};

    QVariantMap player;
    player[QStringLiteral("id")] = world.player().id;
    player[QStringLiteral("type")] = QStringLiteral("player");
    player[QStringLiteral("faction")] = QStringLiteral("player");
    player[QStringLiteral("footprintSize")] = 1;
    player[QStringLiteral("x")] = world.player().position.x - camera.x;
    player[QStringLiteral("y")] = world.player().position.y - camera.y;
    player[QStringLiteral("worldX")] = world.player().position.x;
    player[QStringLiteral("worldY")] = world.player().position.y;
    player[QStringLiteral("hp")] = world.player().hp;
    player[QStringLiteral("maxHp")] = world.player().maxHp;
    player[QStringLiteral("level")] = world.playerLevel();
    player[QStringLiteral("moveDirection")] = directionName(world.player().facingDirection);
    player[QStringLiteral("poisoned")] = world.player().poisonRemainingMs > 0;
    player[QStringLiteral("poisonDps")] = world.player().poisonDps;
    player[QStringLiteral("poisonRemainingMs")] = world.player().poisonRemainingMs;
    units.append(player);

    for (const Unit &enemy : world.enemies()) {
        QVariantMap unit;
        unit[QStringLiteral("id")] = enemy.id;
        unit[QStringLiteral("type")] = QStringLiteral("enemy");
        unit[QStringLiteral("faction")] = QStringLiteral("hostile");
        unit[QStringLiteral("footprintSize")] = 1;
        unit[QStringLiteral("x")] = enemy.position.x - camera.x;
        unit[QStringLiteral("y")] = enemy.position.y - camera.y;
        unit[QStringLiteral("worldX")] = enemy.position.x;
        unit[QStringLiteral("worldY")] = enemy.position.y;
        unit[QStringLiteral("hp")] = enemy.hp;
        unit[QStringLiteral("maxHp")] = enemy.maxHp;
        unit[QStringLiteral("level")] = enemy.level;
        unit[QStringLiteral("poisonDps")] = enemy.poisonDps;
        unit[QStringLiteral("poisonRemainingMs")] = enemy.poisonRemainingMs;
        unit[QStringLiteral("poisoned")] = enemy.poisonRemainingMs > 0;
        unit[QStringLiteral("moveDirection")] = directionName(enemy.facingDirection);
        unit[QStringLiteral("elite")] = enemy.kind == UnitKind::EliteEnemy;
        units.append(unit);
    }
    const auto appendUnit = [&](const Unit &source, const QString &type, const QString &faction) {
        QVariantMap unit;
        unit["id"] = source.id; unit["type"] = type; unit["faction"] = faction;
        unit["x"] = source.position.x - camera.x; unit["y"] = source.position.y - camera.y;
        unit["worldX"] = source.position.x; unit["worldY"] = source.position.y;
        unit["hp"] = source.hp; unit["maxHp"] = source.maxHp; unit["level"] = source.level;
        unit["footprintSize"] = source.footprintSize;
        unit["moveDirection"] = directionName(source.facingDirection);
        unit["poisoned"] = source.poisonRemainingMs > 0;
        unit["poisonDps"] = source.poisonDps;
        unit["poisonRemainingMs"] = source.poisonRemainingMs;
        unit["bossEntryRemainingMs"] = source.bossEntryRemainingMs;
        unit["bossEntryDurationMs"] = source.bossEntryDurationMs;
        units.append(unit);
    };
    for (const Unit &ally : world.allies()) appendUnit(ally, "ally", "player");
    for (const Unit &boss : world.bosses()) appendUnit(boss, "boss", "hostile");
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

QVariantList SnapshotMapper::combatEventsSince(const GameWorld &world, int sequence)
{
    // 事件序号让 QML 能增量消费最近事件，不会因刷新频率不同而重复播放。
    QVariantList events;
    for (const CombatEvent &combatEvent : world.recentCombatEvents()) {
        if (combatEvent.sequence <= sequence) continue;
        QVariantMap event;
        event[QStringLiteral("sequence")] = combatEvent.sequence;
        event[QStringLiteral("attackerId")] = combatEvent.attackerId;
        event[QStringLiteral("targetId")] = combatEvent.targetId;
        event[QStringLiteral("attackerWorldX")] = combatEvent.attackerPosition.x;
        event[QStringLiteral("attackerWorldY")] = combatEvent.attackerPosition.y;
        event[QStringLiteral("targetWorldX")] = combatEvent.targetPosition.x;
        event[QStringLiteral("targetWorldY")] = combatEvent.targetPosition.y;
        event[QStringLiteral("direction")] = directionName(combatEvent.direction);
        events.append(event);
    }
    return events;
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
    event[QStringLiteral("ordinaryEnemy")] = deathEvent->ordinaryEnemy;
    return event;
}

QVariantMap SnapshotMapper::retributionEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto retributionEvent = world.lastRetributionEvent();
    if (!retributionEvent.has_value()) {
        return event;
    }
    event[QStringLiteral("sequence")] = retributionEvent->sequence;
    event[QStringLiteral("attackerId")] = retributionEvent->attackerId;
    event[QStringLiteral("playerWorldX")] = retributionEvent->playerPosition.x;
    event[QStringLiteral("playerWorldY")] = retributionEvent->playerPosition.y;
    event[QStringLiteral("attackerWorldX")] = retributionEvent->attackerPosition.x;
    event[QStringLiteral("attackerWorldY")] = retributionEvent->attackerPosition.y;
    return event;
}

QVariantMap SnapshotMapper::flashBombCastEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto castEvent = world.lastFlashBombCastEvent();
    if (!castEvent.has_value()) return event;
    event[QStringLiteral("sequence")] = castEvent->sequence;
    event[QStringLiteral("objectId")] = castEvent->objectId;
    event[QStringLiteral("originWorldX")] = castEvent->origin.x;
    event[QStringLiteral("originWorldY")] = castEvent->origin.y;
    event[QStringLiteral("centers")] = flashBombCenters(castEvent->centers);
    event[QStringLiteral("range")] = castEvent->range;
    event[QStringLiteral("evolved")] = castEvent->evolved;
    event[QStringLiteral("fuseMs")] = castEvent->fuseMs;
    return event;
}

QVariantMap SnapshotMapper::flashBombDetonationEvent(const GameWorld &world)
{
    QVariantMap event;
    const auto detonationEvent = world.lastFlashBombDetonationEvent();
    if (!detonationEvent.has_value()) return event;
    event[QStringLiteral("sequence")] = detonationEvent->sequence;
    event[QStringLiteral("objectId")] = detonationEvent->objectId;
    event[QStringLiteral("originWorldX")] = detonationEvent->origin.x;
    event[QStringLiteral("originWorldY")] = detonationEvent->origin.y;
    event[QStringLiteral("centers")] = flashBombCenters(detonationEvent->centers);
    event[QStringLiteral("range")] = detonationEvent->range;
    event[QStringLiteral("evolved")] = detonationEvent->evolved;
    return event;
}

QVariantMap SnapshotMapper::stoneBreakEvent(const GameWorld &world)
{
    const auto event = world.lastStoneBreakEvent();
    if (!event.has_value()) return {};
    return {
        {QStringLiteral("sequence"), event->sequence},
        {QStringLiteral("cells"), pointList(event->cells)},
    };
}

QVariantList SnapshotMapper::skillCards(const GameWorld &world)
{
    // 卡牌快照补充本地化键、分类和强调色键，界面无需理解 CardEffect 枚举。
    QVariantList options;
    for (const SkillCard &option : world.pendingSkillOptions()) {
        QVariantMap item;
        item[QStringLiteral("id")] = option.id;
        item[QStringLiteral("isEvolution")] = option.isEvolution;
        item[QStringLiteral("selectable")] = option.selectable;
        switch (option.effect) {
        case CardEffect::UnlockLifesteal: item["title"] = "解锁吸血"; item["description"] = "吸血率 10%"; break;
        case CardEffect::IncreaseLifesteal: item["title"] = "强化吸血"; item["description"] = "吸血率 +5%"; break;
        case CardEffect::UnlockRetribution: item["title"] = "解锁反击"; item["description"] = "免疫一次伤害并反伤 100%"; break;
        case CardEffect::IncreaseRetribution: item["title"] = "强化反击"; item["description"] = "反伤倍率 +50%"; break;
        case CardEffect::ReduceRetributionCooldown: item["title"] = "反击充能"; item["description"] = "冷却 -1秒"; break;
        case CardEffect::UnlockPoison: item["title"] = "解锁毒素"; item["description"] = "25/秒，持续5秒"; break;
        case CardEffect::IncreasePoison: item["title"] = "强化毒素"; item["description"] = "毒伤 +25/秒"; break;
        case CardEffect::UnlockExplosion: item["title"] = "解锁爆炸"; item["description"] = "2倍攻击力"; break;
        case CardEffect::IncreaseExplosionRange: item["title"] = "扩大爆炸"; item["description"] = "范围 +1"; break;
        case CardEffect::ReduceExplosionCooldown: item["title"] = "爆炸充能"; item["description"] = "冷却 -1秒"; break;
        case CardEffect::UnlockDash: item["title"] = "解锁冲刺"; item["description"] = "距离5格，2倍攻击力"; break;
        case CardEffect::ReduceDashCooldown: item["title"] = "冲刺充能"; item["description"] = "冷却 -0.5秒"; break;
        case CardEffect::EvolvePiercingLance: item["title"] = "贯穿之枪"; item["description"] = "距离10格，5倍攻击力并贯穿"; break;
        case CardEffect::EvolveArtIsExplosion: item["title"] = "爆炸就是艺术"; item["description"] = "五个爆点，5倍攻击力"; break;
        case CardEffect::EvolveReanimation: item["title"] = "秽土转生"; item["description"] = "玩家击杀普通或精英敌人后转生为友军"; break;
        }
        item[QStringLiteral("category")] = skillCategory(option.effect);
        item[QStringLiteral("accentKey")] = skillAccentKey(option.effect);
        item[QStringLiteral("effectKey")] = skillEffectKey(option.effect);
        item[QStringLiteral("tierLabel")] = option.isEvolution
            ? QStringLiteral("终极进化")
            : item.value(QStringLiteral("title")).toString().startsWith(QStringLiteral("解锁"))
                ? QStringLiteral("技能解锁") : QStringLiteral("模块强化");
        options.append(item);
    }
    return options;
}

QVariantMap SnapshotMapper::skillStatus(const GameWorld &world)
{
    QVariantMap status;
    const PlayerSkillState &skills = world.skills();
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
    status[QStringLiteral("lifestealUnlocked")] = world.skills().lifestealUnlocked;
    status[QStringLiteral("retributionUnlocked")] = world.skills().retributionUnlocked;
    status[QStringLiteral("retributionCooldownMs")] = world.skills().retributionCooldownMs;
    status[QStringLiteral("retributionCooldownRemainingMs")] = world.skills().retributionCooldownRemainingMs;
    status[QStringLiteral("retributionReady")] = world.skills().retributionReady;
    status[QStringLiteral("poisonUnlocked")] = world.skills().poisonUnlocked;
    status[QStringLiteral("explosionUnlocked")] = world.skills().explosionUnlocked;
    status[QStringLiteral("dashUnlocked")] = world.skills().dashUnlocked;
    status[QStringLiteral("dashName")] = world.skills().piercingLance ? QStringLiteral("贯穿之枪") : QStringLiteral("冲刺");
    status[QStringLiteral("explosionName")] = world.skills().artIsExplosion ? QStringLiteral("爆炸就是艺术") : QStringLiteral("爆炸");

    const int lifestealRank = skills.lifestealUnlocked
        ? 1 + std::max(0, (skills.lifestealPercent - BalanceConfig::lifestealInitialPercent)
            / BalanceConfig::lifestealStepPercent) : 0;
    const int retributionRank = skills.retributionUnlocked
        ? 1 + std::max(0, (skills.retributionPercent - BalanceConfig::retributionInitialPercent)
            / BalanceConfig::retributionPercentStep)
            + std::max(0, (BalanceConfig::retributionInitialCooldownMs
                - skills.retributionCooldownMs) / BalanceConfig::retributionCooldownStepMs) : 0;
    const int poisonRank = skills.poisonUnlocked
        ? 1 + std::max(0, (skills.poisonDps - BalanceConfig::poisonInitialDps)
            / BalanceConfig::poisonDpsStep) : 0;
    const int explosionRank = skills.explosionUnlocked
        ? 1 + std::max(0, skills.explosionRange - BalanceConfig::explosionInitialRange)
            + std::max(0, (BalanceConfig::explosionInitialCooldownMs
                - skills.explosionCooldownMs) / BalanceConfig::explosionCooldownStepMs) : 0;
    const int dashRank = skills.dashUnlocked
        ? 1 + std::max(0, (BalanceConfig::dashInitialCooldownMs
            - skills.dashCooldownMs) / BalanceConfig::dashCooldownStepMs) : 0;

    status[QStringLiteral("talents")] = QVariantList{
        QVariantMap{{"key", "lifesteal"}, {"name", QStringLiteral("吸血")},
            {"rune", "V"}, {"unlocked", skills.lifestealUnlocked},
            {"rank", lifestealRank}, {"evolved", false}},
        QVariantMap{{"key", "retribution"}, {"name", QStringLiteral("反击")},
            {"rune", "C"}, {"unlocked", skills.retributionUnlocked},
            {"rank", retributionRank}, {"evolved", false}},
        QVariantMap{{"key", "poison"}, {"name", skills.reanimation
                ? QStringLiteral("秽土转生") : QStringLiteral("毒素")},
            {"rune", "T"}, {"unlocked", skills.poisonUnlocked},
            {"rank", poisonRank}, {"evolved", skills.reanimation}},
        QVariantMap{{"key", "explosion"}, {"name", skills.artIsExplosion
                ? QStringLiteral("爆炸就是艺术") : QStringLiteral("爆破")},
            {"rune", "X"}, {"unlocked", skills.explosionUnlocked},
            {"rank", explosionRank}, {"evolved", skills.artIsExplosion}},
        QVariantMap{{"key", "dash"}, {"name", skills.piercingLance
                ? QStringLiteral("贯穿之枪") : QStringLiteral("冲刺")},
            {"rune", "D"}, {"unlocked", skills.dashUnlocked},
            {"rank", dashRank}, {"evolved", skills.piercingLance}}
    };
    return status;
}

QVariantMap SnapshotMapper::activeBoss(const GameWorld &world)
{
    if (world.bosses().empty()) return {};
    const Unit &boss = *std::min_element(world.bosses().begin(), world.bosses().end(),
        [](const Unit &a, const Unit &b) { return a.id < b.id; });
    const QString bossName = boss.level >= 100
        ? QStringLiteral("深渊史莱姆王") : QStringLiteral("冰海巨型史莱姆");
    return {{"id", boss.id}, {"name", bossName}, {"level", boss.level},
            {"hp", boss.hp}, {"maxHp", boss.maxHp},
            {"areaCooldownMs", BalanceConfig::bossAreaCooldownMs},
            {"areaCooldownRemainingMs", boss.bossAreaCooldownRemainingMs},
            {"areaWindupRemainingMs", boss.bossAreaWindupRemainingMs},
            {"entryRemainingMs", boss.bossEntryRemainingMs},
            {"entryDurationMs", boss.bossEntryDurationMs},
            {"worldX", boss.position.x}, {"worldY", boss.position.y}};
}

QVariantList SnapshotMapper::bossAttackTelegraphs(const GameWorld &world)
{
    QVariantList result;
    for (const BossAttackTelegraph &telegraph : world.bossAttackTelegraphs()) {
        if (telegraph.cells.empty()) continue;
        int footprintSize = BalanceConfig::bossSize;
        const auto boss = std::find_if(world.bosses().begin(), world.bosses().end(),
                                       [&](const Unit &unit) {
            return unit.id == telegraph.bossId;
        });
        if (boss != world.bosses().end()) footprintSize = boss->footprintSize;
        int minX = telegraph.cells.front().x;
        int maxX = minX;
        int minY = telegraph.cells.front().y;
        int maxY = minY;
        for (const Point cell : telegraph.cells) {
            minX = std::min(minX, cell.x);
            maxX = std::max(maxX, cell.x);
            minY = std::min(minY, cell.y);
            maxY = std::max(maxY, cell.y);
        }
        result.append(QVariantMap{
            {"bossId", telegraph.bossId},
            {"worldX", (minX + maxX) / 2.0},
            {"worldY", (minY + maxY) / 2.0},
            {"radius", BalanceConfig::bossAreaRadius},
            {"footprintSize", footprintSize},
            {"remainingMs", telegraph.remainingMs},
            {"durationMs", BalanceConfig::bossAreaWindupMs},
        });
    }
    return result;
}

QVariantMap SnapshotMapper::bossArrivalEvent(const GameWorld &world)
{
    const auto event = world.lastBossArrivalEvent();
    if (!event.has_value()) return {};
    return {
        {QStringLiteral("sequence"), event->sequence},
        {QStringLiteral("bossId"), event->bossId},
        {QStringLiteral("worldX"), event->position.x},
        {QStringLiteral("worldY"), event->position.y},
        {QStringLiteral("durationMs"), event->durationMs},
    };
}

QVariantMap SnapshotMapper::bossLandingEvent(const GameWorld &world)
{
    const auto event = world.lastBossLandingEvent();
    if (!event.has_value()) return {};
    return {
        {QStringLiteral("sequence"), event->sequence},
        {QStringLiteral("bossId"), event->bossId},
        {QStringLiteral("worldX"), event->position.x},
        {QStringLiteral("worldY"), event->position.y},
        {QStringLiteral("radius"), event->radius},
        {QStringLiteral("damage"), event->damage},
        {QStringLiteral("destroyedStoneCells"), pointList(event->destroyedStoneCells)},
    };
}
