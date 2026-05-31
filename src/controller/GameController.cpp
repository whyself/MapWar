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
    units.append(player);

    for (const Unit &enemy : m_world.enemies()) {
        QVariantMap unit;
        unit["id"] = enemy.id;
        unit["type"] = "enemy";
        unit["x"] = enemy.position.x - camera.x;
        unit["y"] = enemy.position.y - camera.y;
        unit["worldX"] = enemy.position.x;
        unit["worldY"] = enemy.position.y;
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
    };

    for (const Point &point : enemySpawns) {
        map.setTile(point, TileType::Floor);
        m_world.addEnemy(point);
    }
}
