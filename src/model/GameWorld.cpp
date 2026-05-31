#include "GameWorld.h"

#include <algorithm>

#include "CombatSystem.h"
#include "EnemyAiSystem.h"

namespace {
std::pair<int, int> keyFor(Point point)
{
    return {point.x, point.y};
}

struct UpgradePricing
{
    int baseCost = 3;
    int stepCost = 2;
    int maxCost = 25;
};

UpgradePricing pricingFor(UpgradeType type)
{
    switch (type) {
    case UpgradeType::AttackPower:
    case UpgradeType::MaxHp:
        return {3, 2, 25};
    case UpgradeType::AttackSpeed:
    case UpgradeType::MoveSpeed:
        return {4, 3, 35};
    case UpgradeType::LifeSteal:
    case UpgradeType::DashCooldown:
        return {5, 4, 45};
    }
    return {3, 2, 25};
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

void GameWorld::addTokensForTesting(int tokens)
{
    m_tokens += tokens;
}

int GameWorld::upgradeLevel(UpgradeType type) const
{
    const auto found = m_upgradeLevels.find(type);
    if (found == m_upgradeLevels.end()) {
        return 0;
    }
    return found->second;
}

int GameWorld::upgradeCost(UpgradeType type) const
{
    const UpgradePricing pricing = pricingFor(type);
    return std::min(pricing.maxCost, pricing.baseCost + upgradeLevel(type) * pricing.stepCost);
}

bool GameWorld::tryUpgrade(UpgradeType type)
{
    const int cost = upgradeCost(type);
    if (m_tokens < cost) {
        return false;
    }

    m_tokens -= cost;
    ++m_upgradeLevels[type];

    switch (type) {
    case UpgradeType::AttackPower:
        m_player.attackPower += 2;
        break;
    case UpgradeType::MaxHp:
        m_player.maxHp += 20;
        m_player.hp = m_player.maxHp;
        break;
    case UpgradeType::AttackSpeed:
        m_player.attackCooldownMs = std::max(150, m_player.attackCooldownMs - 30);
        break;
    case UpgradeType::MoveSpeed:
        m_player.moveCooldownMs = std::max(100, m_player.moveCooldownMs - 20);
        break;
    case UpgradeType::LifeSteal:
        m_player.lifeStealPercent = std::min(0.5, m_player.lifeStealPercent + 0.05);
        break;
    case UpgradeType::DashCooldown:
        m_dashCooldownMs = std::max(700, m_dashCooldownMs - 120);
        break;
    }

    return true;
}

void GameWorld::setPlayerPosition(Point position)
{
    m_player.position = position;
    rebuildOccupancy();
}

int GameWorld::addEnemy(Point position)
{
    const int id = m_nextUnitId++;
    m_enemies.push_back(createScaledEnemy(id, position));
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

bool GameWorld::tryPlayerDash(Direction direction)
{
    if (m_dashCooldownRemainingMs > 0) {
        return false;
    }

    const Point start = m_player.position;
    Point end = start;
    bool hitEnemy = false;

    for (int step = 0; step < 5; ++step) {
        const Point target = end + offsetFor(direction);
        if (!m_map.isPassable(target)) {
            break;
        }

        const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
            return enemy.position == target;
        });

        if (enemyAtTarget != m_enemies.end()) {
            const int originalAttackPower = m_player.attackPower;
            m_player.attackPower *= 2;
            const AttackResult result = CombatSystem::attack(m_player, *enemyAtTarget);
            recordCombatEvent(m_player, *enemyAtTarget, direction);
            m_player.attackPower = originalAttackPower;
            hitEnemy = true;
            if (result.targetKilled) {
                m_enemies.erase(enemyAtTarget);
                ++m_tokens;
            }
            break;
        }

        if (isOccupied(target)) {
            break;
        }

        end = target;
    }

    m_player.position = end;
    m_dashCooldownRemainingMs = m_dashCooldownMs;
    recordDashEvent(start, end, direction, hitEnemy);
    rebuildOccupancy();
    return true;
}

void GameWorld::tick(int deltaMs)
{
    m_elapsedMs += deltaMs;
    reduceCooldowns(m_player, deltaMs);
    m_dashCooldownRemainingMs = std::max(0, m_dashCooldownRemainingMs - deltaMs);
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
    updateEnemySpawning(deltaMs);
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

std::optional<DashEvent> GameWorld::lastDashEvent() const
{
    return m_lastDashEvent;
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

void GameWorld::recordDashEvent(Point start, Point end, Direction direction, bool hitEnemy)
{
    m_lastDashEvent = DashEvent{
        m_nextDashEventSequence++,
        m_player.id,
        start,
        end,
        direction,
        hitEnemy,
    };
}

void GameWorld::updateEnemySpawning(int deltaMs)
{
    m_spawnCooldownRemainingMs -= deltaMs;
    while (m_spawnCooldownRemainingMs <= 0) {
        spawnScaledEnemy();
        m_spawnCooldownRemainingMs += 5000;
    }
}

bool GameWorld::spawnScaledEnemy()
{
    constexpr int minDistance = 18;
    constexpr int maxDistance = 28;

    for (int attempt = 0; attempt < 160; ++attempt) {
        const int cursor = m_spawnCursor++;
        const int radius = minDistance + (cursor % (maxDistance - minDistance + 1));
        const int edge = (cursor / 11) % 4;
        const int offset = ((cursor * 7) % (radius * 2 + 1)) - radius;

        Point candidate = m_player.position;
        switch (edge) {
        case 0:
            candidate.x += offset;
            candidate.y -= radius;
            break;
        case 1:
            candidate.x += radius;
            candidate.y += offset;
            break;
        case 2:
            candidate.x += offset;
            candidate.y += radius;
            break;
        default:
            candidate.x -= radius;
            candidate.y += offset;
            break;
        }

        if (m_map.isPassable(candidate) && !isOccupied(candidate)) {
            addEnemy(candidate);
            return true;
        }
    }

    return false;
}

Unit GameWorld::createScaledEnemy(int id, Point position) const
{
    Unit enemy = Unit::createEnemy(id, position);
    const int difficultyLevel = m_elapsedMs / 30000;
    enemy.maxHp += difficultyLevel * 6;
    enemy.hp = enemy.maxHp;
    enemy.attackPower += difficultyLevel * 2;
    enemy.moveCooldownMs = std::max(260, enemy.moveCooldownMs - difficultyLevel * 20);
    enemy.attackCooldownMs = std::max(500, enemy.attackCooldownMs - difficultyLevel * 20);
    return enemy;
}

void GameWorld::reduceCooldowns(Unit &unit, int deltaMs)
{
    unit.moveCooldownRemainingMs = std::max(0, unit.moveCooldownRemainingMs - deltaMs);
    unit.attackCooldownRemainingMs = std::max(0, unit.attackCooldownRemainingMs - deltaMs);
    unit.attackWindupRemainingMs = std::max(0, unit.attackWindupRemainingMs - deltaMs);
}
