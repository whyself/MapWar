#include "SkillSystem.h"

#include <algorithm>

std::vector<SkillCard> SkillSystem::basePool(const PlayerSkillState &s)
{
    std::vector<SkillCard> pool;
    pool.push_back({0, s.lifestealUnlocked ? CardEffect::IncreaseLifesteal : CardEffect::UnlockLifesteal, false});
    if (!s.retributionUnlocked) pool.push_back({0, CardEffect::UnlockRetribution, false});
    else {
        pool.push_back({0, CardEffect::IncreaseRetribution, false});
        if (s.retributionCooldownMs > BalanceConfig::retributionMinimumCooldownMs)
            pool.push_back({0, CardEffect::ReduceRetributionCooldown, false});
    }
    pool.push_back({0, s.poisonUnlocked ? CardEffect::IncreasePoison : CardEffect::UnlockPoison, false});
    if (!s.explosionUnlocked) pool.push_back({0, CardEffect::UnlockExplosion, false});
    else {
        if (s.explosionRange < BalanceConfig::explosionMaximumRange)
            pool.push_back({0, CardEffect::IncreaseExplosionRange, false});
        if (s.explosionCooldownMs > BalanceConfig::explosionMinimumCooldownMs)
            pool.push_back({0, CardEffect::ReduceExplosionCooldown, false});
    }
    if (!s.dashUnlocked) pool.push_back({0, CardEffect::UnlockDash, false});
    else if (s.dashCooldownMs > BalanceConfig::dashMinimumCooldownMs)
        pool.push_back({0, CardEffect::ReduceDashCooldown, false});
    return pool;
}

std::vector<SkillCard> SkillSystem::evolutionPool(const PlayerSkillState &s)
{
    std::vector<SkillCard> pool;
    if (!s.piercingLance) pool.push_back({0, CardEffect::EvolvePiercingLance, true});
    if (!s.artIsExplosion) pool.push_back({0, CardEffect::EvolveArtIsExplosion, true});
    if (!s.reanimation) pool.push_back({0, CardEffect::EvolveReanimation, true});
    return pool;
}

void SkillSystem::apply(PlayerSkillState &s, CardEffect effect)
{
    switch (effect) {
    case CardEffect::UnlockLifesteal: s.lifestealUnlocked = true; s.lifestealPercent = BalanceConfig::lifestealInitialPercent; break;
    case CardEffect::IncreaseLifesteal: s.lifestealPercent += BalanceConfig::lifestealStepPercent; break;
    case CardEffect::UnlockRetribution: s.retributionUnlocked = true; s.retributionPercent = BalanceConfig::retributionInitialPercent; s.retributionReady = true; break;
    case CardEffect::IncreaseRetribution: s.retributionPercent += BalanceConfig::retributionPercentStep; break;
    case CardEffect::ReduceRetributionCooldown: s.retributionCooldownMs = std::max(BalanceConfig::retributionMinimumCooldownMs, s.retributionCooldownMs - BalanceConfig::retributionCooldownStepMs); break;
    case CardEffect::UnlockPoison: s.poisonUnlocked = true; s.poisonDps = BalanceConfig::poisonInitialDps; break;
    case CardEffect::IncreasePoison: s.poisonDps += BalanceConfig::poisonDpsStep; break;
    case CardEffect::UnlockExplosion: s.explosionUnlocked = true; break;
    case CardEffect::IncreaseExplosionRange: s.explosionRange = std::min(BalanceConfig::explosionMaximumRange, s.explosionRange + 1); break;
    case CardEffect::ReduceExplosionCooldown: s.explosionCooldownMs = std::max(BalanceConfig::explosionMinimumCooldownMs, s.explosionCooldownMs - BalanceConfig::explosionCooldownStepMs); break;
    case CardEffect::UnlockDash: s.dashUnlocked = true; break;
    case CardEffect::ReduceDashCooldown: s.dashCooldownMs = std::max(BalanceConfig::dashMinimumCooldownMs, s.dashCooldownMs - BalanceConfig::dashCooldownStepMs); break;
    case CardEffect::EvolvePiercingLance: s.dashUnlocked = true; s.piercingLance = true; break;
    case CardEffect::EvolveArtIsExplosion: s.explosionUnlocked = true; s.artIsExplosion = true; break;
    case CardEffect::EvolveReanimation: s.poisonUnlocked = true; s.poisonDps = std::max(s.poisonDps, BalanceConfig::poisonInitialDps); s.reanimation = true; break;
    }
}
