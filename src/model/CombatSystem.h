#pragma once

#include "Unit.h"

struct AttackResult
{
    int damageDealt = 0;
    bool targetKilled = false;
};

class CombatSystem
{
public:
    static AttackResult attack(Unit &attacker, Unit &target);
};
