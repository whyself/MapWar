#pragma once

#include "Point.h"

enum class UnitType
{
    Player,
    Enemy
};

enum class AttackState
{
    Ready,
    WindingUp,
    CoolingDown
};

struct Unit
{
    int id = 0;
    UnitType type = UnitType::Enemy;
    Point position;
    int hp = 1;
    int maxHp = 1;
    int attackPower = 1;
    int attackCooldownMs = 1000;
    int moveCooldownMs = 1000;
    int attackCooldownRemainingMs = 0;
    int moveCooldownRemainingMs = 0;
    int attackWindupRemainingMs = 0;
    double lifeStealPercent = 0.0;
    AttackState attackState = AttackState::Ready;

    static Unit createPlayer(int id, Point position);
    static Unit createEnemy(int id, Point position);
};
