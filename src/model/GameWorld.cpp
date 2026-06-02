#include "GameWorld.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <random>

#include "CombatSystem.h"
#include "EnemyAiSystem.h"

namespace {
std::pair<int, int> keyFor(Point point)
{
    return {point.x, point.y};
}

int experienceRequiredForLevel(int level)
{
    return 20 + (level - 1) * 8;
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

void GameWorld::addExperienceForTesting(int experience)
{
    awardExperience(experience);
}

int GameWorld::playerLevel() const
{
    return m_playerLevel;
}

int GameWorld::playerExperience() const
{
    return m_playerExperience;
}

int GameWorld::playerExperienceToNextLevel() const
{
    return m_playerExperienceToNextLevel;
}

bool GameWorld::isPlayerDead() const
{
    return m_playerDead;
}

bool GameWorld::isUpgradeChoicePending() const
{
    return m_upgradeChoicePending;
}

int GameWorld::dashCooldownMs() const
{
    return m_dashCooldownMs;
}

int GameWorld::dashCooldownRemainingMs() const
{
    return m_dashCooldownRemainingMs;
}

int GameWorld::dashDistance() const
{
    return m_dashDistance;
}

double GameWorld::dashDamageMultiplier() const
{
    return m_dashDamageMultiplier;
}

int GameWorld::explosionCooldownMs() const
{
    return m_explosionCooldownMs;
}

int GameWorld::explosionCooldownRemainingMs() const
{
    return m_explosionCooldownRemainingMs;
}

int GameWorld::explosionRange() const
{
    return m_explosionRange;
}

double GameWorld::explosionDamageMultiplier() const
{
    return m_explosionDamageMultiplier;
}

double GameWorld::lifeStealPercent() const
{
    return m_player.lifeStealPercent;
}

double GameWorld::thornsPercent() const
{
    return m_thornsPercent;
}

int GameWorld::poisonDamagePerSecond() const
{
    return m_poisonDamagePerSecond;
}

bool GameWorld::hasAdvancedExplosion() const
{
    return m_explosionAdvanced;
}

bool GameWorld::hasAdvancedDash() const
{
    return m_dashPierces;
}

const std::vector<SkillUpgradeOption> &GameWorld::pendingSkillOptions() const
{
    return m_pendingSkillOptions;
}

void GameWorld::addPoisonDamageForTesting(int damagePerSecond)
{
    m_poisonDamagePerSecond = std::max(m_poisonDamagePerSecond, damagePerSecond);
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
    (void)type;
    return 0;
}

bool GameWorld::tryUpgrade(UpgradeType type)
{
    (void)type;
    return false;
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
    if (m_playerDead || m_upgradeChoicePending) {
        return false;
    }

    const Point target = m_player.position + offsetFor(direction);
    const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
        return enemy.position == target;
    });

    if (enemyAtTarget != m_enemies.end()) {
        if (m_player.attackCooldownRemainingMs > 0) {
            return false;
        }

        const bool targetKilled = damageEnemy(m_player, enemyAtTarget, direction);
        m_player.attackCooldownRemainingMs = m_player.attackCooldownMs;
        if (targetKilled) {
            m_enemies.erase(enemyAtTarget);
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
    if (m_playerDead || m_upgradeChoicePending || m_dashCooldownRemainingMs > 0) {
        return false;
    }

    const Point start = m_player.position;
    Point end = start;
    bool hitEnemy = false;
    const int originalAttackPower = m_player.attackPower;
    m_player.attackPower = std::max(1, static_cast<int>(std::round(m_player.attackPower * m_dashDamageMultiplier)));

    for (int step = 0; step < m_dashDistance; ++step) {
        const Point target = end + offsetFor(direction);
        if (!m_map.isPassable(target)) {
            break;
        }

        const auto enemyAtTarget = std::find_if(m_enemies.begin(), m_enemies.end(), [target](const Unit &enemy) {
            return enemy.position == target;
        });

        if (enemyAtTarget != m_enemies.end()) {
            hitEnemy = true;
            damageEnemy(m_player, enemyAtTarget, direction);
            if (!m_dashPierces) {
                break;
            }
            m_occupancy.erase(keyFor(target));
        }

        if (isOccupied(target)) {
            break;
        }

        end = target;
    }

    m_player.attackPower = originalAttackPower;
    m_enemies.erase(std::remove_if(m_enemies.begin(), m_enemies.end(), [](const Unit &enemy) {
        return enemy.hp <= 0;
    }), m_enemies.end());
    m_player.position = end;
    m_dashCooldownRemainingMs = m_dashCooldownMs;
    recordDashEvent(start, end, direction, hitEnemy);
    rebuildOccupancy();
    return true;
}

bool GameWorld::tryPlayerExplosion()
{
    if (m_playerDead || m_upgradeChoicePending || m_explosionCooldownRemainingMs > 0) {
        return false;
    }

    bool hitAny = false;
    const int originalAttackPower = m_player.attackPower;
    m_player.attackPower = std::max(1, static_cast<int>(std::round(m_player.attackPower * m_explosionDamageMultiplier)));

    const int offsetDistance = m_explosionRange + 1;
    const std::array<Point, 5> centers = {
        m_player.position,
        m_explosionAdvanced ? m_player.position + Point{offsetDistance, 0} : m_player.position,
        m_explosionAdvanced ? m_player.position + Point{-offsetDistance, 0} : m_player.position,
        m_explosionAdvanced ? m_player.position + Point{0, offsetDistance} : m_player.position,
        m_explosionAdvanced ? m_player.position + Point{0, -offsetDistance} : m_player.position,
    };

    for (auto enemy = m_enemies.begin(); enemy != m_enemies.end();) {
        bool inBlast = false;
        for (const Point &center : centers) {
            const int distance = std::abs(enemy->position.x - center.x) + std::abs(enemy->position.y - center.y);
            inBlast = inBlast || distance <= m_explosionRange;
        }
        if (inBlast) {
            Direction direction = Direction::Right;
            if (enemy->position.x < m_player.position.x) direction = Direction::Left;
            else if (enemy->position.y < m_player.position.y) direction = Direction::Up;
            else if (enemy->position.y > m_player.position.y) direction = Direction::Down;
            hitAny = true;
            if (damageEnemy(m_player, enemy, direction)) {
                enemy = m_enemies.erase(enemy);
                continue;
            }
        }
        ++enemy;
    }

    m_player.attackPower = originalAttackPower;
    m_explosionCooldownRemainingMs = m_explosionCooldownMs;
    rebuildOccupancy();
    (void)hitAny;
    return true;
}

void GameWorld::tick(int deltaMs)
{
    if (m_playerDead || m_upgradeChoicePending) {
        reduceCooldowns(m_player, deltaMs);
        m_dashCooldownRemainingMs = std::max(0, m_dashCooldownRemainingMs - deltaMs);
        m_explosionCooldownRemainingMs = std::max(0, m_explosionCooldownRemainingMs - deltaMs);
        return;
    }

    m_elapsedMs += deltaMs;
    reduceCooldowns(m_player, deltaMs);
    m_dashCooldownRemainingMs = std::max(0, m_dashCooldownRemainingMs - deltaMs);
    m_explosionCooldownRemainingMs = std::max(0, m_explosionCooldownRemainingMs - deltaMs);
    updatePoisons(deltaMs);
    for (Unit &enemy : m_enemies) {
        reduceCooldowns(enemy, deltaMs);

        const int distanceToPlayer = std::max(std::abs(enemy.position.x - m_player.position.x),
                                              std::abs(enemy.position.y - m_player.position.y));
        if (distanceToPlayer > 18) {
            continue;
        }

        if (enemy.attackState == AttackState::WindingUp && enemy.attackWindupRemainingMs == 0) {
            if (EnemyAiSystem::isAdjacent(enemy.position, m_player.position)) {
                const AttackResult result = CombatSystem::attack(enemy, m_player);
                if (m_thornsPercent > 0.0 && result.damageDealt > 0) {
                    const int thornsDamage = std::max(1, static_cast<int>(std::round(result.damageDealt * m_thornsPercent)));
                    enemy.hp = std::max(0, enemy.hp - thornsDamage);
                    if (enemy.hp == 0) {
                        recordDeathEvent(enemy);
                        awardExperience(enemy.experienceReward);
                    }
                }
                if (m_player.position.x < enemy.position.x) {
                    recordCombatEvent(enemy, m_player, Direction::Left);
                } else if (m_player.position.x > enemy.position.x) {
                    recordCombatEvent(enemy, m_player, Direction::Right);
                } else if (m_player.position.y < enemy.position.y) {
                    recordCombatEvent(enemy, m_player, Direction::Up);
                } else {
                    recordCombatEvent(enemy, m_player, Direction::Down);
                }
                if (result.targetKilled) {
                    m_playerDead = true;
                    recordDeathEvent(m_player);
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
    const auto removed = std::remove_if(m_enemies.begin(), m_enemies.end(), [](const Unit &enemy) {
        return enemy.hp <= 0;
    });
    if (removed != m_enemies.end()) {
        m_enemies.erase(removed, m_enemies.end());
        rebuildOccupancy();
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

std::optional<DeathEvent> GameWorld::lastDeathEvent() const
{
    return m_lastDeathEvent;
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

void GameWorld::recordDeathEvent(const Unit &unit)
{
    m_lastDeathEvent = DeathEvent{
        m_nextDeathEventSequence++,
        unit.id,
        unit.position,
    };
}

bool GameWorld::damageEnemy(Unit &attacker, std::vector<Unit>::iterator enemy, Direction direction)
{
    const AttackResult result = CombatSystem::attack(attacker, *enemy);
    recordCombatEvent(attacker, *enemy, direction);
    if (m_poisonDamagePerSecond > 0 && result.damageDealt > 0) {
        enemy->poisonDps = std::max(enemy->poisonDps, m_poisonDamagePerSecond);
        enemy->poisonRemainingMs = std::max(enemy->poisonRemainingMs, 3000);
    }
    if (result.targetKilled) {
        recordDeathEvent(*enemy);
        awardExperience(enemy->experienceReward);
    }
    return result.targetKilled;
}

void GameWorld::updatePoisons(int deltaMs)
{
    for (auto enemy = m_enemies.begin(); enemy != m_enemies.end();) {
        if (enemy->poisonDps > 0 && enemy->poisonRemainingMs > 0) {
            const int damage = std::max(1, enemy->poisonDps * deltaMs / 1000);
            enemy->hp = std::max(0, enemy->hp - damage);
            enemy->poisonRemainingMs = std::max(0, enemy->poisonRemainingMs - deltaMs);
            if (enemy->hp == 0) {
                recordDeathEvent(*enemy);
                awardExperience(enemy->experienceReward);
                enemy = m_enemies.erase(enemy);
                continue;
            }
        }
        ++enemy;
    }
    rebuildOccupancy();
}

void GameWorld::updateEnemySpawning(int deltaMs)
{
    m_spawnCooldownRemainingMs -= deltaMs;
    while (m_spawnCooldownRemainingMs <= 0) {
        spawnEnemyWave();
        m_spawnCooldownRemainingMs += 2500;
    }
}

void GameWorld::spawnEnemyWave()
{
    const int targetEnemyCount = std::min(420, (28 + m_elapsedMs / 4000) * 3);
    const int waveSize = std::min(30, (5 + m_elapsedMs / 15000) * 3);
    for (int i = 0; i < waveSize && static_cast<int>(m_enemies.size()) < targetEnemyCount; ++i) {
        spawnScaledEnemy();
    }
}

bool GameWorld::spawnScaledEnemy()
{
    constexpr int minDistance = 14;
    constexpr int maxDistance = 18;
    constexpr std::array<Point, 8> directions = {
        Point{1, 0},
        Point{1, 1},
        Point{0, 1},
        Point{-1, 1},
        Point{-1, 0},
        Point{-1, -1},
        Point{0, -1},
        Point{1, -1},
    };

    for (int attempt = 0; attempt < 240; ++attempt) {
        const int cursor = m_spawnCursor++;
        const int radius = minDistance + (cursor % (maxDistance - minDistance + 1));
        const Point direction = directions[(cursor / 3) % directions.size()];
        const int tangent = (direction.x != 0 && direction.y != 0) ? 0 : ((cursor * 5) % 7) - 3;

        Point candidate{
            m_player.position.x + direction.x * radius + (direction.y != 0 ? tangent : 0),
            m_player.position.y + direction.y * radius + (direction.x != 0 ? tangent : 0),
        };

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
    enemy.level = 1 + difficultyLevel;
    enemy.maxHp += difficultyLevel * 7;
    enemy.hp = enemy.maxHp;
    enemy.attackPower += difficultyLevel * 2;
    enemy.experienceReward = 6 + difficultyLevel * 3;
    enemy.moveCooldownMs = std::max(260, enemy.moveCooldownMs - difficultyLevel * 20);
    enemy.attackCooldownMs = std::max(500, enemy.attackCooldownMs - difficultyLevel * 20);
    return enemy;
}

void GameWorld::awardExperience(int amount)
{
    if (amount <= 0) {
        return;
    }

    m_playerExperience += amount;
    while (m_playerExperience >= m_playerExperienceToNextLevel) {
        m_playerExperience -= m_playerExperienceToNextLevel;
        applyLevelUp();
        if (m_upgradeChoicePending) {
            break;
        }
    }
}

void GameWorld::applyLevelUp()
{
    ++m_playerLevel;
    m_player.level = m_playerLevel;
    m_playerExperienceToNextLevel = experienceRequiredForLevel(m_playerLevel);
    m_player.maxHp += 8;
    m_player.hp = std::min(m_player.maxHp, m_player.hp + 8);
    m_player.attackPower += 1;
    m_player.moveCooldownMs = std::max(120, m_player.moveCooldownMs - 4);
    m_player.attackCooldownMs = std::max(170, m_player.attackCooldownMs - 4);

    if (m_playerLevel % 3 == 0) {
        createSkillUpgradeChoices();
    }
}

void GameWorld::createSkillUpgradeChoices()
{
    m_pendingSkillOptions.clear();

    constexpr int skillCount = 5;
    static std::mt19937 rng(std::random_device{}());

    std::array<SkillUpgradeType, skillCount> pool = {
        SkillUpgradeType::LifeSteal,
        SkillUpgradeType::Dash,
        SkillUpgradeType::Explosion,
        SkillUpgradeType::Thorns,
        SkillUpgradeType::Poison,
    };
    std::shuffle(pool.begin(), pool.end(), rng);

    SkillUpgradeType first = pool[0];
    SkillUpgradeType second = pool[1];

    if (m_playerLevel >= 20 && (!m_dashPierces || !m_explosionAdvanced)) {
        std::vector<SkillUpgradeType> advancedCandidates;
        if (!m_dashPierces) {
            advancedCandidates.push_back(SkillUpgradeType::Dash);
        }
        if (!m_explosionAdvanced) {
            advancedCandidates.push_back(SkillUpgradeType::Explosion);
        }

        std::uniform_int_distribution<int> advancedPick(0, static_cast<int>(advancedCandidates.size()) - 1);
        first = advancedCandidates[advancedPick(rng)];
        do {
            std::shuffle(pool.begin(), pool.end(), rng);
            second = pool[0];
        } while (second == first);
    }

    if (std::uniform_int_distribution<int>(0, 1)(rng) == 1) {
        std::swap(first, second);
    }

    m_pendingSkillOptions.push_back({m_nextSkillOptionId++, first, 1});
    m_pendingSkillOptions.push_back({m_nextSkillOptionId++, second, 1});
    m_upgradeChoicePending = true;
}

bool GameWorld::chooseSkillUpgrade(int optionId)
{
    const auto found = std::find_if(m_pendingSkillOptions.begin(), m_pendingSkillOptions.end(), [optionId](const SkillUpgradeOption &option) {
        return option.id == optionId;
    });
    if (found == m_pendingSkillOptions.end()) {
        return false;
    }

    applySkillUpgrade(*found);
    m_pendingSkillOptions.clear();
    m_upgradeChoicePending = false;
    return true;
}

void GameWorld::applySkillUpgrade(const SkillUpgradeOption &option)
{
    switch (option.type) {
    case SkillUpgradeType::LifeSteal:
        m_player.lifeStealPercent = std::min(0.80, m_player.lifeStealPercent + 0.12);
        break;
    case SkillUpgradeType::Dash:
        m_dashCooldownMs = std::max(320, m_dashCooldownMs - 240);
        if (m_playerLevel >= 20 && !m_dashPierces) {
            m_dashPierces = true;
        } else if (m_dashDistance < 9) {
            ++m_dashDistance;
        } else {
            m_dashDamageMultiplier = std::min(4.0, m_dashDamageMultiplier + 0.30);
        }
        break;
    case SkillUpgradeType::Explosion:
        m_explosionCooldownMs = std::max(1400, m_explosionCooldownMs - 360);
        if (m_playerLevel >= 20 && !m_explosionAdvanced) {
            m_explosionAdvanced = true;
        } else if (m_explosionRange < 3 && option.id % 2 == 0) {
            ++m_explosionRange;
        } else {
            m_explosionDamageMultiplier = std::min(3.2, m_explosionDamageMultiplier + 0.30);
        }
        break;
    case SkillUpgradeType::Thorns:
        m_thornsPercent = std::min(0.60, m_thornsPercent + 0.12);
        break;
    case SkillUpgradeType::Poison:
        m_poisonDamagePerSecond = std::min(60, m_poisonDamagePerSecond + 10);
        break;
    }
}

void GameWorld::reduceCooldowns(Unit &unit, int deltaMs)
{
    unit.moveCooldownRemainingMs = std::max(0, unit.moveCooldownRemainingMs - deltaMs);
    unit.attackCooldownRemainingMs = std::max(0, unit.attackCooldownRemainingMs - deltaMs);
    unit.attackWindupRemainingMs = std::max(0, unit.attackWindupRemainingMs - deltaMs);
}
