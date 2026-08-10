/**
 * 通过工厂函数创建玩家、敌人、盟友和 Boss，并填充各自的战斗属性、计时器和表现状态默认值。
 */

#include "Unit.h"

#include "model/progression/BalanceConfig.h"

static_assert(BalanceConfig::bossSize % 2 == 1,
              "Boss footprint must have one unambiguous center tile");

Unit Unit::createPlayer(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.kind = UnitKind::Player;
    unit.type = UnitType::Player;
    unit.faction = Faction::Player;
    unit.ownerId = id;
    unit.position = position;
    unit.hp = BalanceConfig::playerInitialHp;
    unit.maxHp = BalanceConfig::playerInitialHp;
    unit.level = 1;
    unit.experienceReward = 0;
    unit.attackPower = BalanceConfig::playerInitialAttack;
    unit.attackCooldownMs = BalanceConfig::playerInitialAttackCooldownMs;
    unit.moveCooldownMs = BalanceConfig::playerInitialMoveCooldownMs;
    return unit;
}

Unit Unit::createEnemy(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.kind = UnitKind::NormalEnemy;
    unit.type = UnitType::Enemy;
    unit.faction = Faction::Hostile;
    unit.ownerId = id;
    unit.position = position;
    unit.hp = BalanceConfig::enemyInitialHp;
    unit.maxHp = BalanceConfig::enemyInitialHp;
    unit.level = 1;
    unit.experienceReward = BalanceConfig::enemyInitialExperience;
    unit.attackPower = BalanceConfig::enemyInitialAttack;
    unit.attackCooldownMs = BalanceConfig::enemyAttackCooldownMs;
    unit.moveCooldownMs = BalanceConfig::enemyMoveCooldownMs;
    return unit;
}

Unit Unit::createBoss(int id, Point position, int maxHp)
{
    Unit unit = createEnemy(id, position);
    unit.kind = UnitKind::Boss;
    unit.footprintSize = BalanceConfig::bossSize;
    unit.hp = maxHp;
    unit.maxHp = maxHp;
    if (maxHp == BalanceConfig::level100BossHp) unit.level = 100;
    else if (maxHp == BalanceConfig::level50BossHp) unit.level = 50;
    unit.experienceReward = 0;
    unit.attackPower = BalanceConfig::bossAttackPower;
    unit.bossAreaDamage = BalanceConfig::bossAreaDamageForMaxHp(maxHp);
    unit.bossEntryDurationMs = BalanceConfig::bossEntryDurationMs;
    unit.attackCooldownMs = BalanceConfig::bossContactCooldownMs;
    unit.moveCooldownMs = BalanceConfig::bossMoveCooldownMs;
    return unit;
}
