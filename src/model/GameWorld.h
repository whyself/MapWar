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

    void setPlayerPosition(Point position);
    int addEnemy(Point position);
    bool tryPlayerAction(Direction direction);
    void tick(int deltaMs);
    std::optional<int> unitAt(Point position) const;
    bool isOccupied(Point position) const;
    std::optional<CombatEvent> lastCombatEvent() const;

private:
    void rebuildOccupancy();
    void recordCombatEvent(const Unit &attacker, const Unit &target, Direction direction);
    static void reduceCooldowns(Unit &unit, int deltaMs);

    TileMap m_map;
    Unit m_player;
    std::vector<Unit> m_enemies;
    int m_nextUnitId = 2;
    int m_tokens = 0;
    int m_nextCombatEventSequence = 1;
    std::optional<CombatEvent> m_lastCombatEvent;
    std::map<std::pair<int, int>, int> m_occupancy;
};
