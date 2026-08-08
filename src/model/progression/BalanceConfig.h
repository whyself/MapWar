#pragma once

#include <algorithm>
#include <cmath>

namespace BalanceConfig {
constexpr int maxPlayerLevel = 100;
constexpr int playerInitialHp = 200;
constexpr int playerHpPerLevel = 15;
constexpr int playerInitialAttack = 20;
constexpr int playerAttackPerLevel = 1;
constexpr int playerInitialAttackCooldownMs = 220;
constexpr int playerMinimumAttackCooldownMs = 120;
constexpr int playerInitialMoveCooldownMs = 220;
constexpr int playerMinimumMoveCooldownMs = 120;

constexpr int enemyInitialHp = 30;
constexpr int enemyInitialAttack = 5;
constexpr int enemyMoveCooldownMs = 750;
constexpr int enemyAttackCooldownMs = 900;
constexpr int enemyInitialExperience = 8;
constexpr int enemyDifficultyStepMs = 20000;
constexpr int initialEnemyCount = 20;
constexpr int spawnIntervalMs = 4000;
constexpr int maximumEnemyCount = 160;
constexpr int spawnMinDistance = 7;
constexpr int spawnMaxDistance = 10;

constexpr int lifestealInitialPercent = 20;
constexpr int lifestealStepPercent = 5;
constexpr int retributionInitialCooldownMs = 5000;
constexpr int retributionMinimumCooldownMs = 2000;
constexpr int retributionCooldownStepMs = 1000;
constexpr int retributionInitialPercent = 100;
constexpr int retributionPercentStep = 50;
constexpr int retributionInvulnerabilityMs = 1000;
constexpr int poisonInitialDps = 50;
constexpr int poisonDpsStep = 25;
constexpr int poisonDurationMs = 3000;
constexpr int explosionInitialCooldownMs = 5000;
constexpr int explosionMinimumCooldownMs = 2000;
constexpr int explosionCooldownStepMs = 1000;
constexpr int explosionInitialRange = 1;
constexpr int explosionMaximumRange = 5;
constexpr double explosionMultiplier = 2.0;
constexpr double evolvedExplosionMultiplier = 5.0;
constexpr int dashInitialCooldownMs = 2000;
constexpr int dashMinimumCooldownMs = 500;
constexpr int dashCooldownStepMs = 500;
constexpr int dashDistance = 5;
constexpr int piercingLanceDistance = 10;
constexpr double dashMultiplier = 2.0;
constexpr double piercingLanceMultiplier = 5.0;

constexpr int bossSize = 3;
constexpr int bossMoveCooldownMs = 1200;
constexpr int bossAttackPower = 100;
constexpr int bossContactCooldownMs = 2500;
constexpr int bossContactWindupMs = 500;
constexpr int bossCrossCooldownMs = 6000;
constexpr int bossCrossWindupMs = 750;
constexpr int bossCrossArmLength = 6;
constexpr int bossCrossThickness = 3;
constexpr int bossCrossDamage = 150;
constexpr int level50BossHp = 10000;
constexpr int level100BossHp = 50000;
constexpr int eliteDifficultyBonus = 10;
constexpr int eliteWaveSize = 10;
constexpr int eliteMoveSpeedMultiplier = 3;
constexpr int eliteAttackMultiplier = 3;

inline int interpolateCooldown(int level, int initialValue, int minimumValue)
{
    const int clamped = std::clamp(level, 1, maxPlayerLevel);
    const double progress = static_cast<double>(clamped - 1) / (maxPlayerLevel - 1);
    return static_cast<int>(std::lround(initialValue + (minimumValue - initialValue) * progress));
}
inline int playerAttackCooldownMs(int level) { return interpolateCooldown(level, playerInitialAttackCooldownMs, playerMinimumAttackCooldownMs); }
inline int playerMoveCooldownMs(int level) { return interpolateCooldown(level, playerInitialMoveCooldownMs, playerMinimumMoveCooldownMs); }
inline int enemyHpAtDifficulty(int difficulty) { return enemyInitialHp + 4 * difficulty + difficulty * difficulty / 3; }
inline int enemyAttackAtDifficulty(int difficulty) { return enemyInitialAttack + difficulty + difficulty * difficulty / 20; }
inline int enemyExperienceAtDifficulty(int difficulty) { return enemyInitialExperience + 3 * difficulty + difficulty * difficulty / 40; }
inline int targetEnemyCount(int elapsedMs) { return std::min(maximumEnemyCount, initialEnemyCount + 3 * (elapsedMs / 15000)); }
inline int spawnWaveSize(int elapsedMs) { return std::min(10, 5 + elapsedMs / 90000); }
inline int experienceRequiredForLevel(int level) { return level >= maxPlayerLevel ? 0 : 20 + (level - 1) * 8; }
}
