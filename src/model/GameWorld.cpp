#include "GameWorld.h"

#include <algorithm>

#include "CombatSystem.h"
#include "EnemyAiSystem.h"

namespace {
std::pair<int, int> keyFor(Point point)
{
    return {point.x, point.y};
}
}

GameWorld::GameWorld(int width, int height)
    : m_map(width, height)
    , m_player(Unit::createPlayer(1, {width / 2, height / 2}))
{
    rebuildOccupancy();
}

TileMap &GameWorld::map()
{
    return m_map;
}

const TileMap &GameWorld::map() const
{
    return m_map;
}

Unit &GameWorld::player()
{
    return m_player;
}

const Unit &GameWorld::player() const
{
    return m_player;
}

const std::vector<Unit> &GameWorld::enemies() const
{
    return m_enemies;
}

int GameWorld::tokens() const
{
    return m_tokens;
}

void GameWorld::setPlayerPosition(Point position)
{
    m_player.position = position;
    rebuildOccupancy();
}

int GameWorld::addEnemy(Point position)
{
    const int id = m_nextUnitId++;
    m_enemies.push_back(Unit::createEnemy(id, position));
    rebuildOccupancy();
    return id;
}

bool GameWorld::tryPlayerAction(Direction direction)
{
    const Point target = m_player.position + offsetFor(direction);
    const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
        return enemy.position == target;
    });

    if (enemyAtTarget != m_enemies.end()) {
        if (m_player.attackCooldownRemainingMs > 0) {
            return false;
        }

        const AttackResult result = CombatSystem::attack(m_player, *enemyAtTarget);
        recordCombatEvent(m_player, *enemyAtTarget, direction);
        m_player.attackCooldownRemainingMs = m_player.attackCooldownMs;
        if (result.targetKilled) {
            m_enemies.erase(enemyAtTarget);
            ++m_tokens;
            rebuildOccupancy();
        }
        return true;
    }

    if (!m_map.isPassable(target) || isOccupied(target)) {
        return false;
    }
    if (m_player.moveCooldownRemainingMs > 0) {
        return false;
    }

    m_player.position = target;
    m_player.moveCooldownRemainingMs = m_player.moveCooldownMs;
    rebuildOccupancy();
    return true;
}

void GameWorld::tick(int deltaMs)
{
    reduceCooldowns(m_player, deltaMs);
    for (Unit &enemy : m_enemies) {
        reduceCooldowns(enemy, deltaMs);

        if (enemy.attackState == AttackState::WindingUp && enemy.attackWindupRemainingMs == 0) {
            if (EnemyAiSystem::isAdjacent(enemy.position, m_player.position)) {
                CombatSystem::attack(enemy, m_player);
                if (m_player.position.x < enemy.position.x) {
                    recordCombatEvent(enemy, m_player, Direction::Left);
                } else if (m_player.position.x > enemy.position.x) {
                    recordCombatEvent(enemy, m_player, Direction::Right);
                } else if (m_player.position.y < enemy.position.y) {
                    recordCombatEvent(enemy, m_player, Direction::Up);
                } else {
                    recordCombatEvent(enemy, m_player, Direction::Down);
                }
            }
            enemy.attackState = AttackState::CoolingDown;
            enemy.attackCooldownRemainingMs = enemy.attackCooldownMs;
        }

        if (enemy.attackState == AttackState::CoolingDown && enemy.attackCooldownRemainingMs == 0) {
            enemy.attackState = AttackState::Ready;
        }

        if (EnemyAiSystem::isAdjacent(enemy.position, m_player.position)) {
            if (enemy.attackState == AttackState::Ready && enemy.attackCooldownRemainingMs == 0) {
                enemy.attackState = AttackState::WindingUp;
                enemy.attackWindupRemainingMs = 250;
            }
            continue;
        }

        if (enemy.moveCooldownRemainingMs == 0) {
            m_occupancy.erase(keyFor(enemy.position));
            const Point next = EnemyAiSystem::chooseGreedyStep(enemy, m_player, m_map, [&](Point point) {
                return isOccupied(point);
            });
            if (next != enemy.position) {
                enemy.position = next;
            }
            enemy.moveCooldownRemainingMs = enemy.moveCooldownMs;
            rebuildOccupancy();
        }
    }
}

std::optional<int> GameWorld::unitAt(Point position) const
{
    const auto found = m_occupancy.find(keyFor(position));
    if (found == m_occupancy.end()) {
        return std::nullopt;
    }
    return found->second;
}

bool GameWorld::isOccupied(Point position) const
{
    return unitAt(position).has_value();
}

std::optional<CombatEvent> GameWorld::lastCombatEvent() const
{
    return m_lastCombatEvent;
}

void GameWorld::rebuildOccupancy()
{
    m_occupancy.clear();
    m_occupancy[keyFor(m_player.position)] = m_player.id;
    for (const Unit &enemy : m_enemies) {
        m_occupancy[keyFor(enemy.position)] = enemy.id;
    }
}

void GameWorld::recordCombatEvent(const Unit &attacker, const Unit &target, Direction direction)
{
    m_lastCombatEvent = CombatEvent{
        m_nextCombatEventSequence++,
        attacker.id,
        target.id,
        attacker.position,
        target.position,
        direction,
    };
}

void GameWorld::reduceCooldowns(Unit &unit, int deltaMs)
{
    unit.moveCooldownRemainingMs = std::max(0, unit.moveCooldownRemainingMs - deltaMs);
    unit.attackCooldownRemainingMs = std::max(0, unit.attackCooldownRemainingMs - deltaMs);
    unit.attackWindupRemainingMs = std::max(0, unit.attackWindupRemainingMs - deltaMs);
}
