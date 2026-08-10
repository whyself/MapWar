/**
 * 定义一次攻击的结果契约和入口。伤害计算保持纯粹，世界层负责奖励、事件和死亡后续处理。
 */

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
    static AttackResult attack(Unit &attacker, Unit &target, double damageMultiplier = 1.0);
};
