/**
 * 定义单位身份、阵营/种类、战斗数值、冷却状态、中毒状态及 Boss 预警状态。
 */

#pragma once

#include "Point.h"
#include "Direction.h"

enum class Faction { Player, Hostile };
enum class UnitKind { Player, NormalEnemy, EliteEnemy, Ally, Boss };
enum class UnitType { Player, Enemy };

enum class SpiritRole { Hunter, Oracle, Charger };

enum class AttackState
{
    Ready,
    WindingUp,
    CoolingDown
};

struct Unit
{
    int id = 0;
    UnitKind kind = UnitKind::NormalEnemy;
    UnitType type = UnitType::Enemy;
    Faction faction = Faction::Hostile;
    int ownerId = 0;
    SpiritRole role = SpiritRole::Hunter;
    int specialCooldown = 0;
    int frozenMs = 0;
    int pattern = 0;
    int footprintSize = 1;
    Point position;
    Direction facingDirection = Direction::Down;
    int hp = 1;
    int maxHp = 1;
    int level = 1;
    int experienceReward = 1;
    int attackPower = 1;
    int attackCooldownMs = 1000;
    int moveCooldownMs = 1000;
    int attackCooldownRemainingMs = 0;
    int moveCooldownRemainingMs = 0;
    int attackWindupRemainingMs = 0;
    int poisonDps = 0;
    int poisonRemainingMs = 0;
    int poisonDamageRemainder = 0;
    int poisonOwnerId = 0;
    int invulnerabilityRemainingMs = 0;
    int bossAreaCooldownRemainingMs = 3500;
    int bossAreaWindupRemainingMs = 0;
    int bossAreaDamage = 0;
    int bossEntryRemainingMs = 0;
    int bossEntryDurationMs = 0;
    int bossContactCooldownRemainingMs = 0;
    int bossContactWindupRemainingMs = 0;
    int bossContactTargetId = 0;
    AttackState attackState = AttackState::Ready;

    static Unit createPlayer(int id, Point position);
    static Unit createEnemy(int id, Point position);
    static Unit createBoss(int id, Point position, int maxHp);
};
