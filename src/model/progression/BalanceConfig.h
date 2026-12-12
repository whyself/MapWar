/**
 * 集中保存平衡参数：玩家成长、敌人缩放、冷却、技能数值、刷怪节奏和 Boss 等级阈值。
 */

#pragma once

#include <algorithm>
#include <cmath>

namespace BalanceConfig {
constexpr int maxPlayerLevel = 100;
constexpr int playerInitialHp = 300;
constexpr int playerHpPerLevel = 15;
constexpr int playerInitialAttack = 20;
constexpr int playerAttackPerLevel = 1;
constexpr int playerInitialAttackCooldownMs = 220;
constexpr int playerMinimumAttackCooldownMs = 120;
constexpr int playerInitialMoveCooldownMs = 220;
constexpr int playerMinimumMoveCooldownMs = 120;
constexpr int playerRespawnInvulnerabilityMs = 2000;

constexpr int enemyInitialHp = 30;
constexpr int enemyInitialAttack = 5;
constexpr int enemyMoveCooldownMs = 750;
constexpr int enemyAttackCooldownMs = 900;
constexpr int enemyInitialExperience = 8;
constexpr int enemyDifficultyStepMs = 20000;
constexpr int initialEnemyCount = 20;
constexpr int chainWindowMs = 3000;
constexpr int pursuitDistance = 20;
constexpr int recycleDistance = 28;
constexpr int spawnIntervalMs = 4000;
constexpr int maximumEnemyCount = 160;
constexpr int spawnMinDistance = 7;
constexpr int spawnMaxDistance = 10;

constexpr int lifestealInitialPercent = 10;
constexpr int lifestealStepPercent = 5;
constexpr int retributionInitialCooldownMs = 5000;
constexpr int retributionMinimumCooldownMs = 2000;
constexpr int retributionCooldownStepMs = 1000;
constexpr int retributionInitialPercent = 100;
constexpr int retributionPercentStep = 50;
constexpr int retributionInvulnerabilityMs = 1000;
constexpr int poisonInitialDps = 25;
constexpr int poisonDpsStep = 25;
constexpr int poisonDurationMs = 5000;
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
constexpr int bossEntryDurationMs = 900;
constexpr int bossMoveCooldownMs = 1200;
constexpr int bossAttackPower = 100;
constexpr int bossContactCooldownMs = 1200;
constexpr int bossContactWindupMs = 350;
constexpr int bossAreaCooldownMs = 3500;
constexpr int bossAreaWindupMs = 600;
constexpr int bossAreaRadius = 8;
constexpr int level50BossAreaDamage = 50;
constexpr int level100BossAreaDamage = 100;
constexpr int level50BossHp = 10000;
constexpr int level100BossHp = 50000;
constexpr int eliteDifficultyBonus = 10;
constexpr int eliteWaveSize = 20;
constexpr int eliteMoveSpeedMultiplier = 1;
constexpr int eliteAttackMultiplier = 1;

inline int interpolateCooldown(int level, int initialValue, int minimumValue)
{
    const int clamped = std::clamp(level, 1, maxPlayerLevel);
    const double progress = static_cast<double>(clamped - 1) / (maxPlayerLevel - 1);
    return static_cast<int>(std::lround(initialValue + (minimumValue - initialValue) * progress));
}
inline int playerAttackCooldownMs(int level) { return interpolateCooldown(level, playerInitialAttackCooldownMs, playerMinimumAttackCooldownMs); }
inline int playerMoveCooldownMs(int level) { return interpolateCooldown(level, playerInitialMoveCooldownMs, playerMinimumMoveCooldownMs); }
inline int enemyHpAtDifficulty(int difficulty) { return enemyInitialHp + 4 * difficulty + difficulty * difficulty / 2; }
inline int enemyAttackAtDifficulty(int difficulty) { return enemyInitialAttack + difficulty + difficulty * difficulty / 12; }
inline int enemyExperienceAtDifficulty(int difficulty) { return enemyInitialExperience + 3 * difficulty + difficulty * difficulty / 15; }
inline int targetEnemyCount(int elapsedMs) { return std::min(maximumEnemyCount, initialEnemyCount + 3 * (elapsedMs / 15000)); }
inline int spawnWaveSize(int elapsedMs) { return std::min(10, 5 + elapsedMs / 90000); }
inline int experienceRequiredForLevel(int level) { return level >= maxPlayerLevel ? 0 : 20 + (level - 1) * 6; }
inline int bossAreaDamageForMaxHp(int maxHp) { return maxHp >= level100BossHp ? level100BossAreaDamage : level50BossAreaDamage; }
}
