#include <QtTest/QtTest>

#include "model/progression/BalanceConfig.h"
#include "model/world/GameWorld.h"

class GameWorldTest : public QObject
{
    Q_OBJECT
private slots:
    void playerMovesAndAttacksOnTheGrid()
    {
        GameWorld world(10, 10);
        world.setPlayerPosition({2, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().position, Point({3, 2}));
        world.tick(400);
        const int id = world.addEnemy({4, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.enemyByIdForTesting(id).hp, 25);
    }

    void normalEnemyPopulationUsesReducedCurve()
    {
        QCOMPARE(BalanceConfig::targetEnemyCount(0), 12);
        QCOMPARE(BalanceConfig::targetEnemyCount(300000), 52);
        QCOMPARE(BalanceConfig::targetEnemyCount(900000), 120);
        QCOMPARE(BalanceConfig::spawnWaveSize(0), 2);
        QCOMPARE(BalanceConfig::spawnWaveSize(600000), 6);
    }

    void normalEnemyGrowthIsFasterWithoutSpeedGrowth()
    {
        GameWorld world(60, 60);
        world.tick(200000);
        const int id = world.addEnemy({5, 5});
        const Unit &enemy = world.enemyByIdForTesting(id);
        QCOMPARE(enemy.level, 11);
        QCOMPARE(enemy.maxHp, 135);
        QCOMPARE(enemy.attackPower, 26);
        QCOMPARE(enemy.moveCooldownMs, 750);
        QCOMPARE(enemy.attackCooldownMs, 900);
    }

    void encounterStartsWithTwelveEnemies()
    {
        GameWorld world(80, 80);
        world.initializeEncounter();
        QCOMPARE(world.enemies().size(), std::size_t(12));
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
