#include "GameController.h"

#include <QRandomGenerator>
#include <QVariantMap>

GameController::GameController(QObject *parent)
    : GameController(0xC0FFEEu, parent)
{
}

GameController::GameController(quint32 mapSeed, QObject *parent)
    : QObject(parent)
    , m_world(300, 300)
    , m_mapSeed(mapSeed)
{
    seedPrototypeWorld();
}

int GameController::playerHp() const
{
    return m_world.player().hp;
}

int GameController::playerMaxHp() const
{
    return m_world.player().maxHp;
}

int GameController::playerTokens() const
{
    return m_world.tokens();
}

int GameController::playerLevel() const
{
    return m_world.playerLevel();
}

int GameController::playerExperience() const
{
    return m_world.playerExperience();
}

int GameController::playerExperienceToNextLevel() const
{
    return m_world.playerExperienceToNextLevel();
}

bool GameController::playerDead() const
{
    return m_world.isPlayerDead();
}

bool GameController::upgradeChoicePending() const
{
    return m_world.isUpgradeChoicePending();
}

int GameController::cameraX() const
{
    return m_world.player().position.x;
}

int GameController::cameraY() const
{
    return m_world.player().position.y;
}

void GameController::moveUp()
{
    act(Direction::Up);
}

void GameController::moveDown()
{
    act(Direction::Down);
}

void GameController::moveLeft()
{
    act(Direction::Left);
}

void GameController::moveRight()
{
    act(Direction::Right);
}

void GameController::update(int deltaMs)
{
    m_world.tick(deltaMs);
    emit stateChanged();
}

QVariantList GameController::visibleTiles(int columns, int rows) const
{
    QVariantList tiles;
    if (columns <= 0 || rows <= 0) {
        return tiles;
    }

    const int startX = cameraX() - columns / 2;
    const int startY = cameraY() - rows / 2;

    for (int screenY = 0; screenY < rows; ++screenY) {
        for (int screenX = 0; screenX < columns; ++screenX) {
            const Point worldPoint{startX + screenX, startY + screenY};
            QVariantMap tile;
            tile["screenX"] = screenX;
            tile["screenY"] = screenY;
            tile["worldX"] = worldPoint.x;
            tile["worldY"] = worldPoint.y;
            tile["type"] = m_world.map().tileAt(worldPoint) == TileType::Floor ? "floor" : "stone";
            tiles.append(tile);
        }
    }

    return tiles;
}

QVariantList GameController::visibleUnits() const
{
    QVariantList units;
    const Point camera{cameraX(), cameraY()};

    QVariantMap player;
    player["id"] = m_world.player().id;
    player["type"] = "player";
    player["x"] = m_world.player().position.x - camera.x;
    player["y"] = m_world.player().position.y - camera.y;
    player["worldX"] = m_world.player().position.x;
    player["worldY"] = m_world.player().position.y;
    player["hp"] = m_world.player().hp;
    player["maxHp"] = m_world.player().maxHp;
    player["level"] = m_world.playerLevel();
    units.append(player);

    for (const Unit &enemy : m_world.enemies()) {
        QVariantMap unit;
        unit["id"] = enemy.id;
        unit["type"] = "enemy";
        unit["x"] = enemy.position.x - camera.x;
        unit["y"] = enemy.position.y - camera.y;
        unit["worldX"] = enemy.position.x;
        unit["worldY"] = enemy.position.y;
        unit["hp"] = enemy.hp;
        unit["maxHp"] = enemy.maxHp;
        unit["level"] = enemy.level;
        unit["poisonDps"] = enemy.poisonDps;
        unit["poisonRemainingMs"] = enemy.poisonRemainingMs;
        units.append(unit);
    }

    return units;
}

QVariantMap GameController::lastCombatEvent() const
{
    QVariantMap event;
    const std::optional<CombatEvent> combatEvent = m_world.lastCombatEvent();
    if (!combatEvent.has_value()) {
        return event;
    }

    event["sequence"] = combatEvent->sequence;
    event["attackerId"] = combatEvent->attackerId;
    event["targetId"] = combatEvent->targetId;
    event["attackerWorldX"] = combatEvent->attackerPosition.x;
    event["attackerWorldY"] = combatEvent->attackerPosition.y;
    event["targetWorldX"] = combatEvent->targetPosition.x;
    event["targetWorldY"] = combatEvent->targetPosition.y;

    switch (combatEvent->direction) {
    case Direction::Up:
        event["direction"] = "up";
        break;
    case Direction::Down:
        event["direction"] = "down";
        break;
    case Direction::Left:
        event["direction"] = "left";
        break;
    case Direction::Right:
        event["direction"] = "right";
        break;
    }

    return event;
}

QVariantMap GameController::lastDashEvent() const
{
    QVariantMap event;
    const std::optional<DashEvent> dashEvent = m_world.lastDashEvent();
    if (!dashEvent.has_value()) {
        return event;
    }

    event["sequence"] = dashEvent->sequence;
    event["unitId"] = dashEvent->unitId;
    event["startWorldX"] = dashEvent->startPosition.x;
    event["startWorldY"] = dashEvent->startPosition.y;
    event["endWorldX"] = dashEvent->endPosition.x;
    event["endWorldY"] = dashEvent->endPosition.y;
    event["hitEnemy"] = dashEvent->hitEnemy;

    switch (dashEvent->direction) {
    case Direction::Up:
        event["direction"] = "up";
        break;
    case Direction::Down:
        event["direction"] = "down";
        break;
    case Direction::Left:
        event["direction"] = "left";
        break;
    case Direction::Right:
        event["direction"] = "right";
        break;
    }

    return event;
}

QVariantMap GameController::lastDeathEvent() const
{
    QVariantMap event;
    const std::optional<DeathEvent> deathEvent = m_world.lastDeathEvent();
    if (!deathEvent.has_value()) {
        return event;
    }

    event["sequence"] = deathEvent->sequence;
    event["unitId"] = deathEvent->unitId;
    event["worldX"] = deathEvent->position.x;
    event["worldY"] = deathEvent->position.y;
    return event;
}

int GameController::upgradeCost(const QString &type) const
{
    return m_world.upgradeCost(upgradeTypeFromString(type));
}

int GameController::upgradeLevel(const QString &type) const
{
    return m_world.upgradeLevel(upgradeTypeFromString(type));
}

bool GameController::upgrade(const QString &type)
{
    const bool upgraded = m_world.tryUpgrade(upgradeTypeFromString(type));
    if (upgraded) {
        emit stateChanged();
    }
    return upgraded;
}

QVariantList GameController::skillUpgradeOptions() const
{
    QVariantList options;
    for (const SkillUpgradeOption &option : m_world.pendingSkillOptions()) {
        QVariantMap item;
        item["id"] = option.id;
        switch (option.type) {
        case SkillUpgradeType::LifeSteal:
            item["type"] = "lifeSteal";
            item["title"] = m_world.lifeStealPercent() <= 0.0 ? "解锁吸血" : "强化吸血";
            item["description"] = "吸血率 +20%，最高 100%。当前 " + QString::number(static_cast<int>(m_world.lifeStealPercent() * 100)) + "%。";
            break;
        case SkillUpgradeType::Dash:
            item["type"] = "dash";
            if (option.amount == 2) {
                item["title"] = "异化：超频闪击";
                item["description"] = "冲刺极致突破！击杀敌人 100% 重置冲刺冷却，最大距离 +1 格。";
            } else if (m_world.playerLevel() % 20 == 0 && !m_world.hasAdvancedDash()) {
                item["title"] = "异化：贯穿冲刺";
                item["description"] = "异化：冲刺贯穿路径内所有敌人（击杀返还50%冷却，每穿过一人伤害倍率 +0.5）。";
            } else {
                item["title"] = m_world.hasAdvancedDash() ? "强化贯穿冲刺" : "强化冲刺";
                item["description"] = "冷却 -0.30秒，距离最高 9 格，之后伤害倍率 +0.50。";
            }
            break;
        case SkillUpgradeType::Explosion:
            item["type"] = "explosion";
            if (option.amount == 2) {
                item["title"] = "异化：大崩灭";
                item["description"] = "核爆坍塌！5重爆炸的波及范围均 +1，且中心点伤害倍率 +1.0。";
            } else if (m_world.playerLevel() % 20 == 0 && !m_world.hasAdvancedExplosion()) {
                item["title"] = "异化：五重爆炸";
                item["description"] = "异化：中心和上下左右同时产生 5 个爆炸（支持多重伤害叠加）。";
            } else {
                item["title"] = m_world.hasAdvancedExplosion() ? "强化五重爆炸" : "强化爆炸";
                item["description"] = "冷却 -0.50秒，范围最高 3 格，伤害倍率 +0.60。";
            }
            break;
        case SkillUpgradeType::Thorns:
            item["type"] = "thorns";
            item["title"] = "强化反伤";
            item["description"] = "受击时反弹本次伤害的 40%，最高 200%。当前 " + QString::number(static_cast<int>(m_world.thornsPercent() * 100)) + "%。";
            break;
        case SkillUpgradeType::Poison:
            item["type"] = "poison";
            item["title"] = "强化毒素";
            item["description"] = "命中敌人后附加 3 秒中毒，每秒伤害 +25，最高 150。当前每秒 " + QString::number(m_world.poisonDamagePerSecond()) + "。";
            break;
        }
        options.append(item);
    }
    return options;
}

bool GameController::chooseSkillUpgrade(int optionId)
{
    const bool upgraded = m_world.chooseSkillUpgrade(optionId);
    if (upgraded) {
        emit stateChanged();
    }
    return upgraded;
}

QVariantMap GameController::skillStatus() const
{
    QVariantMap status;
    status["attackPower"] = m_world.player().attackPower;
    status["maxHp"] = m_world.player().maxHp;
    status["attackCooldownMs"] = m_world.player().attackCooldownMs;
    status["moveCooldownMs"] = m_world.player().moveCooldownMs;
    status["lifeStealPercent"] = m_world.lifeStealPercent();
    status["dashCooldownMs"] = m_world.dashCooldownMs();
    status["dashCooldownRemainingMs"] = m_world.dashCooldownRemainingMs();
    status["dashDistance"] = m_world.dashDistance();
    status["dashDamageMultiplier"] = m_world.dashDamageMultiplier();
    status["explosionCooldownMs"] = m_world.explosionCooldownMs();
    status["explosionCooldownRemainingMs"] = m_world.explosionCooldownRemainingMs();
    status["explosionRange"] = m_world.explosionRange();
    status["explosionDamageMultiplier"] = m_world.explosionDamageMultiplier();
    status["thornsPercent"] = m_world.thornsPercent();
    status["poisonDamagePerSecond"] = m_world.poisonDamagePerSecond();
    status["advancedDash"] = m_world.hasAdvancedDash();
    status["advancedExplosion"] = m_world.hasAdvancedExplosion();
    return status;
}

bool GameController::explosion()
{
    const bool exploded = m_world.tryPlayerExplosion();
    if (exploded) {
        emit stateChanged();
    }
    return exploded;
}

bool GameController::dashUp()
{
    return dash(Direction::Up);
}

bool GameController::dashDown()
{
    return dash(Direction::Down);
}

bool GameController::dashLeft()
{
    return dash(Direction::Left);
}

bool GameController::dashRight()
{
    return dash(Direction::Right);
}

void GameController::act(Direction direction)
{
    m_world.tryPlayerAction(direction);
    emit stateChanged();
}

bool GameController::dash(Direction direction)
{
    const bool dashed = m_world.tryPlayerDash(direction);
    if (dashed) {
        emit stateChanged();
    }
    return dashed;
}

UpgradeType GameController::upgradeTypeFromString(const QString &type)
{
    if (type == "attack") {
        return UpgradeType::AttackPower;
    }
    if (type == "maxHp") {
        return UpgradeType::MaxHp;
    }
    if (type == "attackSpeed") {
        return UpgradeType::AttackSpeed;
    }
    if (type == "moveSpeed") {
        return UpgradeType::MoveSpeed;
    }
    if (type == "lifeSteal") {
        return UpgradeType::LifeSteal;
    }
    return UpgradeType::DashCooldown;
}

void GameController::seedPrototypeWorld()
{
    TileMap &map = m_world.map();
    QRandomGenerator random(m_mapSeed);
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            if (random.bounded(100) < 8) {
                map.setTile({x, y}, TileType::Stone);
            }
        }
    }

    const Point spawn = m_world.player().position;
    for (int y = spawn.y - 3; y <= spawn.y + 3; ++y) {
        for (int x = spawn.x - 3; x <= spawn.x + 3; ++x) {
            map.setTile({x, y}, TileType::Floor);
        }
    }

    const QList<Point> enemySpawns = {
        {spawn.x + 8, spawn.y},
        {spawn.x - 7, spawn.y + 4},
        {spawn.x + 5, spawn.y - 6},
        {spawn.x - 5, spawn.y - 5},
        {spawn.x + 10, spawn.y + 3},
        {spawn.x - 9, spawn.y - 2},
        {spawn.x + 3, spawn.y + 8},
        {spawn.x - 2, spawn.y + 9},
        {spawn.x + 11, spawn.y - 5},
        {spawn.x - 11, spawn.y + 5},
        {spawn.x + 12, spawn.y + 7},
        {spawn.x - 12, spawn.y - 7},
        {spawn.x + 7, spawn.y + 11},
        {spawn.x - 7, spawn.y - 11},
        {spawn.x + 13, spawn.y - 1},
        {spawn.x - 13, spawn.y + 1},
        {spawn.x + 1, spawn.y + 13},
        {spawn.x - 1, spawn.y - 13},
        {spawn.x + 14, spawn.y + 4},
        {spawn.x - 14, spawn.y - 4},
        {spawn.x + 4, spawn.y - 14},
        {spawn.x - 4, spawn.y + 14},
        {spawn.x + 15, spawn.y - 8},
        {spawn.x - 15, spawn.y + 8},
        {spawn.x + 8, spawn.y + 15},
        {spawn.x - 8, spawn.y - 15},
        {spawn.x + 16, spawn.y + 10},
        {spawn.x - 16, spawn.y - 10},
    };

    for (const Point &point : enemySpawns) {
        map.setTile(point, TileType::Floor);
        m_world.addEnemy(point);
    }
}
