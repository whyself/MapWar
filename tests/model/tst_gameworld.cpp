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
        QCOMPARE(world.enemyByIdForTesting(id).hp, 10);
        QCOMPARE(world.score(), std::int64_t(20));
    }

    void normalEnemyPopulationUsesModerateCurve()
    {
        QCOMPARE(BalanceConfig::targetEnemyCount(0), 20);
        QCOMPARE(BalanceConfig::targetEnemyCount(300000), 80);
        QCOMPARE(BalanceConfig::targetEnemyCount(900000), 160);
        QCOMPARE(BalanceConfig::spawnWaveSize(0), 5);
        QCOMPARE(BalanceConfig::spawnWaveSize(600000), 10);
    }

    void normalEnemyGrowthIsNonlinearWithoutSpeedGrowth()
    {
        QCOMPARE(BalanceConfig::enemyHpAtDifficulty(0), 30);
        QCOMPARE(BalanceConfig::enemyHpAtDifficulty(5), 62);
        QCOMPARE(BalanceConfig::enemyHpAtDifficulty(20), 310);
        QCOMPARE(BalanceConfig::enemyAttackAtDifficulty(20), 58);
        QCOMPARE(BalanceConfig::enemyExperienceAtDifficulty(20), 94);
        QVERIFY(BalanceConfig::enemyHpAtDifficulty(20) - BalanceConfig::enemyHpAtDifficulty(15)
                > BalanceConfig::enemyHpAtDifficulty(5) - BalanceConfig::enemyHpAtDifficulty(0));

        GameWorld world(60, 60);
        world.tick(200000);
        const int id = world.addEnemy({5, 5});
        const Unit &enemy = world.enemyByIdForTesting(id);
        QCOMPARE(enemy.level, 11);
        QCOMPARE(enemy.maxHp, 120);
        QCOMPARE(enemy.attackPower, 23);
        QCOMPARE(enemy.experienceReward, 44);
        QCOMPARE(enemy.moveCooldownMs, 750);
        QCOMPARE(enemy.attackCooldownMs, 900);
    }

    void encounterStartsWithTwentyEnemies()
    {
        GameWorld world(80, 80);
        world.initializeEncounter();
        QCOMPARE(world.enemies().size(), std::size_t(20));
        for (const Unit &enemy : world.enemies()) {
            const int distance = std::max(std::abs(enemy.position.x - world.player().position.x),
                                          std::abs(enemy.position.y - world.player().position.y));
            QVERIFY(distance >= BalanceConfig::spawnMinDistance);
            QVERIFY(distance <= BalanceConfig::spawnMaxDistance);
        }
        QVERIFY(world.isUpgradeChoicePending());
        QCOMPARE(world.pendingSkillOptions().size(), std::size_t(3));
        for (const SkillCard &card : world.pendingSkillOptions()) QVERIFY(!card.isEvolution);
    }

    void playerCanRespawnAndDeathCountOnlyMarksTransitions()
    {
        GameWorld world(20, 20);
        world.setPlayerPosition({15, 15});
        const int enemyId = world.addEnemy({0, 0});
        world.player().poisonDps = 50;
        world.player().poisonRemainingMs = 3000;

        world.damagePlayerForTesting(enemyId, 1000);
        QVERIFY(world.isPlayerDead());
        QCOMPARE(world.playerDeathCount(), 1);
        world.damagePlayerForTesting(enemyId, 1000);
        QCOMPARE(world.playerDeathCount(), 1);

        QVERIFY(world.respawnPlayer());
        QVERIFY(!world.isPlayerDead());
        QCOMPARE(world.player().hp, world.player().maxHp);
        QCOMPARE(world.player().poisonDps, 0);
        QCOMPARE(world.player().poisonRemainingMs, 0);
        QCOMPARE(world.player().invulnerabilityRemainingMs,
                 BalanceConfig::playerRespawnInvulnerabilityMs);
        QVERIFY(!world.respawnPlayer());

        world.damagePlayerForTesting(enemyId, 1000);
        QCOMPARE(world.player().hp, world.player().maxHp);
        world.tick(BalanceConfig::playerRespawnInvulnerabilityMs);
        world.damagePlayerForTesting(enemyId, 1000);
        QVERIFY(world.isPlayerDead());
        QCOMPARE(world.playerDeathCount(), 2);
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
