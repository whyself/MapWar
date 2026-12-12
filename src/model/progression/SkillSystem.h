/**
 * 定义技能卡效果以及由成长和战斗系统共同使用的玩家技能状态。
 */

#pragma once

#include <vector>
#include "Night.h"

#include "model/progression/BalanceConfig.h"

enum class EvolutionId { PiercingLance, ArtIsExplosion, Reanimation };
enum class CardEffect {
    UnlockLifesteal, IncreaseLifesteal,
    UnlockRetribution, IncreaseRetribution, ReduceRetributionCooldown,
    UnlockPoison, IncreasePoison,
    UnlockExplosion, IncreaseExplosionRange, ReduceExplosionCooldown,
    UnlockDash, ReduceDashCooldown,
    EvolvePiercingLance, EvolveArtIsExplosion, EvolveReanimation
};

struct SkillCard
{
    int id = 0;
    CardEffect effect = CardEffect::UnlockLifesteal;
    bool isEvolution = false;
    bool selectable = true;
    Relic relic = Relic::None;
};

struct PlayerSkillState
{
    bool lifestealUnlocked = false;
    int lifestealPercent = 0;
    bool retributionUnlocked = false;
    int retributionPercent = 0;
    int retributionCooldownMs = BalanceConfig::retributionInitialCooldownMs;
    int retributionCooldownRemainingMs = 0;
    bool retributionReady = false;
    bool poisonUnlocked = false;
    int poisonDps = 0;
    bool explosionUnlocked = false;
    int explosionCooldownMs = BalanceConfig::explosionInitialCooldownMs;
    int explosionCooldownRemainingMs = 0;
    int explosionRange = BalanceConfig::explosionInitialRange;
    bool dashUnlocked = false;
    int dashCooldownMs = BalanceConfig::dashInitialCooldownMs;
    int dashCooldownRemainingMs = 0;
    bool piercingLance = false;
    bool artIsExplosion = false;
    bool reanimation = false;
};

class SkillSystem
{
public:
    static std::vector<SkillCard> basePool(const PlayerSkillState &skills);
    static std::vector<SkillCard> evolutionPool(const PlayerSkillState &skills);
    static void apply(PlayerSkillState &skills, CardEffect effect);
};
