#pragma once

#include <map>
#include <cstdint>
#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "model/core/Direction.h"
#include "model/core/TileMap.h"
#include "model/core/Unit.h"
#include "model/progression/SkillSystem.h"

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

struct DeathEvent
{
    int sequence = 0;
    int unitId = 0;
    Point position;
};

struct RetributionEvent
{
    int sequence = 0;
    int attackerId = 0;
    Point playerPosition;
    Point attackerPosition;
};

struct BossAttackTelegraph
{
    int bossId = 0;
    std::vector<Point> cells;
    int remainingMs = 0;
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
    explicit GameWorld(int width, int height, std::uint32_t randomSeed = std::random_device{}());

    TileMap &map();
    const TileMap &map() const;
    Unit &player();
    const Unit &player() const;
    const std::vector<Unit> &enemies() const;
    const std::vector<Unit> &allies() const;
    const std::vector<Unit> &bosses() const;
    const std::vector<BossAttackTelegraph> &bossAttackTelegraphs() const;
    std::vector<Point> occupiedCells(const Unit &unit) const;
    int tokens() const;
    void addTokensForTesting(int tokens);
    void addExperienceForTesting(int experience);
    int playerLevel() const;
    int playerExperience() const;
    int playerExperienceToNextLevel() const;
    std::int64_t score() const;
    int playerDeathCount() const;
    bool isPlayerDead() const;
    bool isVictory() const;
    int elapsedMs() const;
    double experienceMultiplier() const;
    void setExperienceMultiplier(double multiplier);
    bool isUpgradeChoicePending() const;
    int dashCooldownMs() const;
    int dashCooldownRemainingMs() const;
    int dashDistance() const;
    double dashDamageMultiplier() const;
    int explosionCooldownMs() const;
    int explosionCooldownRemainingMs() const;
    int explosionRange() const;
    double explosionDamageMultiplier() const;
    double lifeStealPercent() const;
    double thornsPercent() const;
    int poisonDamagePerSecond() const;
    bool hasAdvancedExplosion() const;
    bool hasAdvancedDash() const;
    bool hasDashResetOnKill() const;
    bool hasExplosionCoreAmplified() const;
    const PlayerSkillState &skills() const;
    const std::vector<SkillCard> &pendingSkillOptions() const;
    void unlockSkillForTesting(CardEffect effect);
    void evolveForTesting(EvolutionId evolution);
    Unit &enemyByIdForTesting(int id);
    void damagePlayerForTesting(int enemyId, int damage);
    void applyPoisonForTesting(int enemyId, int ownerId, int dps, int durationMs);
    int addAllyForTesting(Point position);
    Unit &allyByIdForTesting(int id);
    void stepAllyAiForTesting(int id);
    int addBossForTesting(Point position, int maxHp);
    Unit &bossByIdForTesting(int id);
    bool moveBossForTesting(int id, Direction direction);
    void startBossAreaForTesting(int id);
    void startBossContactForTesting(int id, int targetId);
    void stepBossAiForTesting(int id);
    void damageBossForTesting(int id, int sourceId, int damage);
    void evaluateLevelMilestonesForTesting();
    void addPoisonDamageForTesting(int damagePerSecond);
    int upgradeLevel(UpgradeType type) const;
    int upgradeCost(UpgradeType type) const;
    bool tryUpgrade(UpgradeType type);
    bool chooseSkillUpgrade(int optionId);
    bool skipSkillUpgrade();
    bool respawnPlayer();

    void setPlayerPosition(Point position);
    int addEnemy(Point position);
    void initializeEncounter();
    bool tryPlayerAction(Direction direction);
    bool tryPlayerDash(Direction direction);
    bool tryPlayerExplosion();
    void tick(int deltaMs);
    std::optional<int> unitAt(Point position) const;
    bool isOccupied(Point position) const;
    std::optional<CombatEvent> lastCombatEvent() const;
    std::optional<DashEvent> lastDashEvent() const;
    std::optional<DeathEvent> lastDeathEvent() const;
    std::optional<RetributionEvent> lastRetributionEvent() const;

private:
    void rebuildOccupancy();
    void recordCombatEvent(const Unit &attacker, const Unit &target, Direction direction);
    void recordDashEvent(Point start, Point end, Direction direction, bool hitEnemy);
    void recordDeathEvent(const Unit &unit);
    void recordRetributionEvent(const Unit &attacker);
    void markPlayerDead();
    void updateEnemySpawning(int deltaMs);
    bool spawnScaledEnemy();
    void spawnEnemyWave();
    Unit createEnemyAtDifficulty(int id, Point position, int difficultyLevel) const;
    Unit createScaledEnemy(int id, Point position) const;
    Unit createEliteEnemy(int id, Point position) const;
    void spawnEliteWave(Point bossCenter);
    void flushPendingEliteWaves();
    void awardExperience(int amount);
    void applyLevelUp();
    void createSkillUpgradeChoices();
    void applySkillUpgrade(const SkillCard &option);
    void addScoreForPlayerFactionDamage(Faction sourceFaction, int actualDamage);
    void reanimateEnemy(const Unit &enemy);
    void handleEnemyDeath(const Unit &enemy, UnitKind killerKind);
    void handleBossDeath(const Unit &boss);
    bool damageEnemy(Unit &attacker, std::vector<Unit>::iterator enemy, Direction direction);
    bool damageBoss(Unit &attacker, Unit &boss, Direction direction);
    int damagePlayer(Unit &attacker, int attemptedDamage);
    void updatePoisons(int deltaMs);
    void updateAllies(int deltaMs);
    void stepAlly(Unit &ally);
    void updateBosses(int deltaMs);
    void spawnBossForReachedLevel();
    bool spawnBoss(int maxHp);
    bool moveBoss(Unit &boss, Direction direction);
    void startBossAreaAttack(Unit &boss);
    void applyBossAreaAttack(Unit &boss);
    static void reduceCooldowns(Unit &unit, int deltaMs);

    TileMap m_map;
    Unit m_player;
    std::vector<Unit> m_enemies;
    std::vector<Unit> m_allies;
    std::vector<Unit> m_bosses;
    std::vector<BossAttackTelegraph> m_bossAttackTelegraphs;
    std::vector<Point> m_pendingEliteWaveCenters;
    bool m_level50BossSpawned = false;
    bool m_level100BossSpawned = false;
    std::mt19937 m_rng;
    int m_nextUnitId = 2;
    int m_tokens = 0;
    std::map<UpgradeType, int> m_upgradeLevels;
    int m_nextCombatEventSequence = 1;
    int m_nextDashEventSequence = 1;
    int m_nextDeathEventSequence = 1;
    int m_nextRetributionEventSequence = 1;
    int m_dashCooldownMs = 1200;
    int m_dashCooldownRemainingMs = 0;
    int m_dashDistance = 5;
    double m_dashDamageMultiplier = 2.0;
    bool m_dashPierces = false;
    int m_explosionCooldownMs = 3000;
    int m_explosionCooldownRemainingMs = 0;
    int m_explosionRange = 1;
    double m_explosionDamageMultiplier = 1.5;
    bool m_explosionAdvanced = false;
    bool m_dashResetOnKill = false;
    bool m_explosionCoreAmplified = false;
    double m_thornsPercent = 0.0;
    int m_poisonDamagePerSecond = 0;
    int m_playerLevel = 1;
    int m_playerExperience = 0;
    int m_playerExperienceToNextLevel = 20;
    std::int64_t m_score = 0;
    int m_lifestealHealingRemainder = 0;
    int m_playerDeathCount = 0;
    bool m_playerDead = false;
    bool m_upgradeChoicePending = false;
    int m_nextSkillOptionId = 1;
    int m_elapsedMs = 0;
    double m_experienceMultiplier = 1.0;
    double m_experienceRemainder = 0.0;
    bool m_victory = false;
    int m_spawnCooldownRemainingMs = 0;
    int m_spawnCursor = 0;
    bool m_openingDrawCreated = false;
    PlayerSkillState m_skills;
    std::vector<SkillCard> m_pendingSkillOptions;
    std::optional<CombatEvent> m_lastCombatEvent;
    std::optional<DashEvent> m_lastDashEvent;
    std::optional<DeathEvent> m_lastDeathEvent;
    std::optional<RetributionEvent> m_lastRetributionEvent;
    std::map<std::pair<int, int>, int> m_occupancy;
};
