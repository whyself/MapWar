/**
 * 计算一次攻击：限制并缩放尝试伤害，修改目标生命值，并报告格挡、实际伤害和是否击杀。
 */

#include "CombatSystem.h"

#include <algorithm>
#include <cmath>

AttackResult CombatSystem::attack(Unit &attacker, Unit &target, double damageMultiplier)
{
    const int previousHp = target.hp;
    const int attemptedDamage = std::max(0, static_cast<int>(std::lround(
        attacker.attackPower * std::max(0.0, damageMultiplier))));
    target.hp = std::max(0, target.hp - attemptedDamage);

    AttackResult result;
    result.attemptedDamage = attemptedDamage;
    result.damageDealt = previousHp - target.hp;
    result.targetKilled = target.hp == 0;

    return result;
}
