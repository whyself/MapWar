#include "Unit.h"

Unit Unit::createPlayer(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.type = UnitType::Player;
    unit.position = position;
    unit.hp = 100;
    unit.maxHp = 100;
    unit.attackPower = 10;
    unit.attackCooldownMs = 600;
    unit.moveCooldownMs = 400;
    unit.lifeStealPercent = 0.0;
    return unit;
}

Unit Unit::createEnemy(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.type = UnitType::Enemy;
    unit.position = position;
    unit.hp = 20;
    unit.maxHp = 20;
    unit.attackPower = 3;
    unit.attackCooldownMs = 900;
    unit.moveCooldownMs = 500;
    unit.lifeStealPercent = 0.0;
    return unit;
}
