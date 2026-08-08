#include <QtTest/QtTest>

#include "model/core/Unit.h"
#include "model/progression/BalanceConfig.h"

class ProgressionTest : public QObject
{
    Q_OBJECT
private slots:
    void newBalanceStartsWithStrongerSlowerEnemy()
    {
        const Unit enemy = Unit::createEnemy(2, {4, 4});
        QCOMPARE(enemy.maxHp, 35);
        QCOMPARE(enemy.attackPower, 6);
        QCOMPARE(enemy.moveCooldownMs, 750);
        QCOMPARE(enemy.attackCooldownMs, 900);
        QCOMPARE(enemy.experienceReward, 8);
    }

    void playerCooldownsReachTheirFloorsAtLevelOneHundred()
    {
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(1), 350);
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(50), 261);
        QCOMPARE(BalanceConfig::playerAttackCooldownMs(100), 170);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(1), 220);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(50), 171);
        QCOMPARE(BalanceConfig::playerMoveCooldownMs(100), 120);
    }
};

QTEST_MAIN(ProgressionTest)
#include "tst_progression.moc"
