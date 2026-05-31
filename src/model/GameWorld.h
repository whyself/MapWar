#pragma once

#include <map>
#include <optional>
#include <utility>
#include <vector>

#include "Direction.h"
#include "TileMap.h"
#include "Unit.h"

struct CombatEvent
{
    int sequence = 0;
    int attackerId = 0;
    int targetId = 0;
    Point attackerPosition;
    Point targetPosition;
    Direction direction = Direction::Right;
};

struct DashEvent
{
    int sequence = 0;
    int unitId = 0;
    Point startPosition;
    Point endPosition;
    Direction direction = Direction::Right;
    bool hitEnemy = false;
};

enum class UpgradeType
{
    AttackPower,
    MaxHp,
    AttackSpeed,
    MoveSpeed,
    LifeSteal,
    DashCooldown
};

class GameWorld
{
public:
    GameWorld(int width, int height);

    TileMap &map();
    const TileMap &map() const;
    Unit &player();
    const Unit &player() const;
    const std::vector<Unit> &enemies() const;
    int tokens() const;
    void addTokensForTesting(int tokens);
    int upgradeLevel(UpgradeType type) const;
    int upgradeCost(UpgradeType type) const;
    bool tryUpgrade(UpgradeType type);

    void setPlayerPosition(Point position);
    int addEnemy(Point position);
    bool tryPlayerAction(Direction direction);
    bool tryPlayerDash(Direction direction);
    void tick(int deltaMs);
    std::optional<int> unitAt(Point position) const;
    bool isOccupied(Point position) const;
    std::optional<CombatEvent> lastCombatEvent() const;
    std::optional<DashEvent> lastDashEvent() const;

private:
    void rebuildOccupancy();
    void recordCombatEvent(const Unit &attacker, const Unit &target, Direction direction);
    void recordDashEvent(Point start, Point end, Direction direction, bool hitEnemy);
    void updateEnemySpawning(int deltaMs);
    bool spawnScaledEnemy();
    Unit createScaledEnemy(int id, Point position) const;
    static void reduceCooldowns(Unit &unit, int deltaMs);

    TileMap m_map;
    Unit m_player;
    std::vector<Unit> m_enemies;
    int m_nextUnitId = 2;
    int m_tokens = 0;
    std::map<UpgradeType, int> m_upgradeLevels;
    int m_nextCombatEventSequence = 1;
    int m_nextDashEventSequence = 1;
    int m_dashCooldownMs = 1600;
    int m_dashCooldownRemainingMs = 0;
    int m_elapsedMs = 0;
    int m_spawnCooldownRemainingMs = 5000;
    int m_spawnCursor = 0;
    std::optional<CombatEvent> m_lastCombatEvent;
    std::optional<DashEvent> m_lastDashEvent;
    std::map<std::pair<int, int>, int> m_occupancy;
};
