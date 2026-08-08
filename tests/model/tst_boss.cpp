#include <QtTest/QtTest>

#include "model/ai/BossSystem.h"
#include "model/world/GameWorld.h"

class BossTest : public QObject
{
    Q_OBJECT
private:
    static void advanceTo(GameWorld &world, int level)
    {
        while (world.playerLevel() < level) {
            if (world.isUpgradeChoicePending())
                world.chooseSkillUpgrade(world.pendingSkillOptions().front().id);
            world.addExperienceForTesting(world.playerExperienceToNextLevel() - world.playerExperience());
        }
    }

private slots:
    void bossesSpawnAtFiftyAndOneHundredOnlyOnce()
    {
        GameWorld world(80, 80, 42u);
        advanceTo(world, 50);
        QCOMPARE(world.bosses().size(), std::size_t(1));
        QCOMPARE(world.bosses().front().maxHp, 1000);
        world.evaluateLevelMilestonesForTesting();
        QCOMPARE(world.bosses().size(), std::size_t(1));
        advanceTo(world, 100);
        QCOMPARE(world.bosses().size(), std::size_t(2));
        QCOMPARE(world.bosses().back().maxHp, 3000);
    }

    void bossOccupiesNineCellsAndCrushesStone()
    {
        GameWorld world(30, 30);
        const int id = world.addBossForTesting({10, 10}, 1000);
        QCOMPARE(world.occupiedCells(world.bossByIdForTesting(id)).size(), std::size_t(9));
        for (int y = 9; y <= 11; ++y) world.map().setTile({12, y}, TileType::Stone);
        QVERIFY(world.moveBossForTesting(id, Direction::Right));
        for (int y = 9; y <= 11; ++y) QCOMPARE(world.map().tileAt({12, y}), TileType::Floor);
    }

    void crossHasThreeWideSixLongArms()
    {
        const auto cells = BossSystem::crossCells({10, 10});
        QVERIFY(std::find(cells.begin(), cells.end(), Point{10, 4}) != cells.end());
        QVERIFY(std::find(cells.begin(), cells.end(), Point{9, 4}) != cells.end());
        QVERIFY(std::find(cells.begin(), cells.end(), Point{16, 11}) != cells.end());
        QVERIFY(std::find(cells.begin(), cells.end(), Point{7, 7}) == cells.end());
    }

    void crossAndContactRespectWindups()
    {
        GameWorld world(30, 30);
        world.player().maxHp = world.player().hp = 500;
        world.setPlayerPosition({10, 4});
        const int id = world.addBossForTesting({10, 10}, 1000);
        world.startBossCrossForTesting(id);
        world.tick(749);
        QCOMPARE(world.player().hp, 500);
        world.tick(1);
        QCOMPARE(world.player().hp, 350);
        QCOMPARE(world.player().poisonDps, 50);
        world.player().poisonDps = 0;
        world.player().poisonRemainingMs = 0;
        world.startBossContactForTesting(id, world.player().id);
        world.tick(499);
        QCOMPARE(world.player().hp, 350);
        world.tick(1);
        QCOMPARE(world.player().hp, 250);
    }
};

QTEST_MAIN(BossTest)
#include "tst_boss.moc"
