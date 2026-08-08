#pragma once

#include "model/core/Unit.h"

struct AttackResult
{
    int attemptedDamage = 0;
    int damageDealt = 0;
    int reflectedDamage = 0;
    bool blocked = false;
    bool targetKilled = false;
};

class CombatSystem
{
public:
    static AttackResult attack(Unit &attacker, Unit &target);
};
