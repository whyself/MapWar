#include "GameController.h"

#include "SnapshotMapper.h"

#include <QRandomGenerator>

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
    return SnapshotMapper::visibleTiles(m_world, cameraX(), cameraY(), columns, rows);
}

qint64 GameController::score() const
{
    return static_cast<qint64>(m_world.score());
}

QVariantList GameController::visibleUnits() const
{
    return SnapshotMapper::visibleUnits(m_world, cameraX(), cameraY());
}

QVariantMap GameController::lastCombatEvent() const
{
    return SnapshotMapper::combatEvent(m_world);
}

QVariantMap GameController::lastDashEvent() const
{
    return SnapshotMapper::dashEvent(m_world);
}

QVariantMap GameController::lastDeathEvent() const
{
    return SnapshotMapper::deathEvent(m_world);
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
    return SnapshotMapper::skillCards(m_world);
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
    return SnapshotMapper::skillStatus(m_world);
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
