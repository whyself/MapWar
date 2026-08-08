#include "CombatSystem.h"

#include <algorithm>

AttackResult CombatSystem::attack(Unit &attacker, Unit &target)
{
    const int previousHp = target.hp;
    target.hp = std::max(0, target.hp - attacker.attackPower);

    AttackResult result;
    result.attemptedDamage = attacker.attackPower;
    result.damageDealt = previousHp - target.hp;
    result.targetKilled = target.hp == 0;

    if (attacker.lifeStealPercent > 0.0 && result.damageDealt > 0) {
        const int healing = static_cast<int>(result.damageDealt * attacker.lifeStealPercent);
        attacker.hp = std::min(attacker.maxHp, attacker.hp + healing);
    }

    return result;
}
