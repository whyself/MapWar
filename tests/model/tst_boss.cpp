#include <QtTest/QtTest>

#include "model/ai/BossSystem.h"
#include "model/world/GameWorld.h"

class BossTest : public QObject
{
    Q_OBJECT
private:
    static void resolveUpgradeChoice(GameWorld &world)
    {
        if (!world.isUpgradeChoicePending()) return;
        const auto selectable = std::find_if(world.pendingSkillOptions().begin(),
                                              world.pendingSkillOptions().end(),
                                              [](const SkillCard &card) { return card.selectable; });
        if (selectable != world.pendingSkillOptions().end())
            QVERIFY(world.chooseSkillUpgrade(selectable->id));
        else
            QVERIFY(world.skipSkillUpgrade());
    }

    static void advanceTo(GameWorld &world, int level)
    {
        while (world.playerLevel() < level) {
            if (world.isUpgradeChoicePending()) {
                const auto selectable = std::find_if(world.pendingSkillOptions().begin(),
                                                      world.pendingSkillOptions().end(),
                                                      [](const SkillCard &card) { return card.selectable; });
                if (selectable != world.pendingSkillOptions().end())
                    world.chooseSkillUpgrade(selectable->id);
                else
                    world.skipSkillUpgrade();
            }
            world.addExperienceForTesting(world.playerExperienceToNextLevel() - world.playerExperience());
        }
        resolveUpgradeChoice(world);
    }

private slots:
    void bossesSpawnAtFiftyAndOneHundredOnlyOnce()
    {
        GameWorld world(80, 80, 42u);
        advanceTo(world, 50);
        QCOMPARE(world.bosses().size(), std::size_t(1));
        QCOMPARE(world.bosses().front().maxHp, 10000);
        QCOMPARE(world.bosses().front().level, 50);
        const auto firstElite = std::find_if(world.enemies().begin(), world.enemies().end(), [](const Unit &unit) {
            return unit.kind == UnitKind::EliteEnemy;
        });
        QVERIFY(firstElite != world.enemies().end());
        QCOMPARE(std::count_if(world.enemies().begin(), world.enemies().end(), [](const Unit &unit) {
            return unit.kind == UnitKind::EliteEnemy;
        }), BalanceConfig::eliteWaveSize);
        QCOMPARE(firstElite->level, 11);
        QCOMPARE(firstElite->maxHp, BalanceConfig::enemyHpAtDifficulty(10));
        QCOMPARE(firstElite->attackPower,
                 BalanceConfig::enemyAttackAtDifficulty(10));
        QCOMPARE(firstElite->moveCooldownMs, BalanceConfig::enemyMoveCooldownMs);
        QCOMPARE(firstElite->attackCooldownMs, BalanceConfig::enemyAttackCooldownMs);
        world.evaluateLevelMilestonesForTesting();
        QCOMPARE(world.bosses().size(), std::size_t(1));
        advanceTo(world, 100);
        QCOMPARE(world.bosses().size(), std::size_t(2));
        QCOMPARE(world.bosses().back().maxHp, 50000);
        QCOMPARE(world.bosses().back().level, 100);
    }

    void finalBossSpawnRetriesAfterBlockedMilestoneAttempt()
    {
        GameWorld world(80, 80, 42u);
        world.setPlayerPosition({40, 40});
        std::vector<int> eastBlockers;
        std::vector<int> westBlockers;
        std::vector<int> northBlockers;
        std::vector<int> southBlockers;
        for (int radius = BalanceConfig::spawnMinDistance;
             radius <= BalanceConfig::spawnMaxDistance; ++radius) {
            eastBlockers.push_back(world.addEnemy({40 + radius, 40}));
            westBlockers.push_back(world.addEnemy({40 - radius, 40}));
            northBlockers.push_back(world.addEnemy({40, 40 + radius}));
            southBlockers.push_back(world.addEnemy({40, 40 - radius}));
        }

        advanceTo(world, 100);
        QVERIFY(world.bosses().empty());
        for (int i = 0; i < static_cast<int>(eastBlockers.size()); ++i) {
            world.enemyByIdForTesting(eastBlockers.at(i)).position = {5 + i, 5};
            world.enemyByIdForTesting(westBlockers.at(i)).position = {5 + i, 7};
            world.enemyByIdForTesting(northBlockers.at(i)).position = {5 + i, 9};
            world.enemyByIdForTesting(southBlockers.at(i)).position = {5 + i, 11};
        }
        world.setPlayerPosition(world.player().position);

        world.tick(1);

        QVERIFY(std::any_of(world.bosses().begin(), world.bosses().end(), [](const Unit &boss) {
            return boss.level == 100 && boss.maxHp == BalanceConfig::level100BossHp;
        }));
    }

    void killThatReachesBossLevelSafelyFlushesTenElites()
    {
        GameWorld world(80, 80, 42u);
        advanceTo(world, 49);
        world.addExperienceForTesting(world.playerExperienceToNextLevel() - world.playerExperience() - 1);
        world.setPlayerPosition({40, 40});
        const int enemyId = world.addEnemy({41, 40});
        world.enemyByIdForTesting(enemyId).hp = 1;

        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.playerLevel(), 50);
        resolveUpgradeChoice(world);
        QCOMPARE(world.bosses().size(), std::size_t(1));
        QCOMPARE(std::count_if(world.enemies().begin(), world.enemies().end(), [](const Unit &unit) {
            return unit.kind == UnitKind::EliteEnemy;
        }), BalanceConfig::eliteWaveSize);
    }

    void bossOccupiesNineCellsAndCrushesStone()
    {
        GameWorld world(30, 30);
        for (int y = 9; y <= 11; ++y)
            for (int x = 9; x <= 11; ++x)
                world.map().setTile({x, y}, TileType::Stone);
        const int id = world.addBossForTesting({10, 10}, 1000);
        QCOMPARE(world.occupiedCells(world.bossByIdForTesting(id)).size(), std::size_t(9));
        for (int y = 9; y <= 11; ++y)
            for (int x = 9; x <= 11; ++x)
                QCOMPARE(world.map().tileAt({x, y}), TileType::Floor);
        for (int y = 9; y <= 11; ++y) world.map().setTile({12, y}, TileType::Stone);
        QVERIFY(world.moveBossForTesting(id, Direction::Right));
        for (int y = 9; y <= 11; ++y) QCOMPARE(world.map().tileAt({12, y}), TileType::Floor);
        QVERIFY(world.lastStoneBreakEvent().has_value());
        QCOMPARE(world.lastStoneBreakEvent()->cells.size(), std::size_t(3));
    }

    void bossAreaIsAnEightTileGridCircle()
    {
        const auto cells = BossSystem::attackAreaCells({10, 10});
        QVERIFY(std::find(cells.begin(), cells.end(), Point{18, 10}) != cells.end());
        QVERIFY(std::find(cells.begin(), cells.end(), Point{15, 15}) != cells.end());
        QVERIFY(std::find(cells.begin(), cells.end(), Point{16, 16}) == cells.end());
        QVERIFY(cells.size() > std::size_t(150));
    }

    void areaAndContactUseStrongerFasterAttacks()
    {
        GameWorld world(30, 30);
        QCOMPARE(BalanceConfig::eliteWaveSize, 20);
        QCOMPARE(BalanceConfig::bossAttackPower, 100);
        QCOMPARE(BalanceConfig::bossContactCooldownMs, 1200);
        QCOMPARE(BalanceConfig::level50BossAreaDamage, 50);
        QCOMPARE(BalanceConfig::level100BossAreaDamage, 100);
        QCOMPARE(BalanceConfig::bossAreaCooldownMs, 3500);
        world.player().maxHp = world.player().hp = 1000;
        world.setPlayerPosition({10, 4});
        const int id = world.addBossForTesting({10, 10}, BalanceConfig::level50BossHp);
        QCOMPARE(world.bossByIdForTesting(id).bossAreaDamage, 50);
        world.startBossAreaForTesting(id);
        world.tick(599);
        QCOMPARE(world.player().hp, 1000);
        world.tick(1);
        QCOMPARE(world.player().hp, 950);
        QCOMPARE(world.player().poisonDps, 0);
        world.startBossContactForTesting(id, world.player().id);
        world.tick(350);
        QCOMPARE(world.player().hp,950); // Out of reach at the end of the windup.
        auto origin=world.bossByIdForTesting(id).position;
        world.setPlayerPosition(origin+Point{0,-2});
        world.startBossContactForTesting(id, world.player().id);
        world.tick(349);
        QCOMPARE(world.player().hp, 950);
        world.tick(1);
        QCOMPARE(world.player().hp, 850);
        QVERIFY(world.lastCombatEvent().has_value());
        QCOMPARE(world.lastCombatEvent()->attackerId, id);
        QCOMPARE(world.lastCombatEvent()->targetId, world.player().id);

        GameWorld lateBossWorld(30, 30);
        lateBossWorld.player().maxHp = lateBossWorld.player().hp = 1000;
        lateBossWorld.setPlayerPosition({10, 4});
        const int lateBoss = lateBossWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level100BossHp);
        QCOMPARE(lateBossWorld.bossByIdForTesting(lateBoss).bossAreaDamage, 100);
        lateBossWorld.startBossAreaForTesting(lateBoss);
        lateBossWorld.tick(BalanceConfig::bossAreaWindupMs);
        QCOMPARE(lateBossWorld.player().hp, 900);

        GameWorld lethalAreaWorld(30, 30);
        lethalAreaWorld.player().hp = 40;
        lethalAreaWorld.setPlayerPosition({10, 4});
        const int lethalBoss = lethalAreaWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level50BossHp);
        lethalAreaWorld.startBossAreaForTesting(lethalBoss);
        lethalAreaWorld.tick(BalanceConfig::bossAreaWindupMs);
        QVERIFY(lethalAreaWorld.isPlayerDead());
        QCOMPARE(lethalAreaWorld.playerDeathCount(), 1);
    }

    void playerSkillsDamageBossAndAddScore()
    {
        GameWorld normal(30, 30);
        normal.setPlayerPosition({8, 10});
        normal.player().attackPower = 10;
        normal.addBossForTesting({10, 10}, 100);
        QVERIFY(normal.tryPlayerAction(Direction::Right));
        QCOMPARE(normal.bosses().front().hp, 90);
        QCOMPARE(normal.score(), std::int64_t(10));

        GameWorld explosion(30, 30);
        explosion.setPlayerPosition({10, 10});
        explosion.player().attackPower = 10;
        explosion.unlockSkillForTesting(CardEffect::UnlockExplosion);
        explosion.addBossForTesting({12, 10}, 100);
        QVERIFY(explosion.tryPlayerExplosion());
        QCOMPARE(explosion.bosses().front().hp, 100);
        explosion.tick(650);
        QCOMPARE(explosion.bosses().front().hp, 80);
        QCOMPARE(explosion.score(), std::int64_t(20));

        GameWorld dash(30, 10);
        dash.setPlayerPosition({2, 5});
        dash.player().attackPower = 10;
        dash.unlockSkillForTesting(CardEffect::UnlockDash);
        dash.addBossForTesting({8, 5}, 100);
        QVERIFY(dash.tryPlayerDash(Direction::Right));
        QCOMPARE(dash.bosses().front().hp, 80);
        QCOMPARE(dash.score(), std::int64_t(20));
    }

    void piercingLancePassesBossAndDamagesOnlyOnce()
    {
        GameWorld world(30, 5);
        world.setPlayerPosition({2, 2});
        world.player().attackPower = 10;
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.evolveForTesting(EvolutionId::PiercingLance);
        world.addBossForTesting({10, 2}, 10000);

        QVERIFY(world.tryPlayerDash(Direction::Right));
        QCOMPARE(world.player().position, Point({12, 2}));
        QCOMPARE(world.bosses().front().hp, 9950);
        QCOMPARE(world.score(), std::int64_t(50));
    }

    void bossAreaDealsOneTimeDamageWithoutPoison()
    {
        GameWorld playerWorld(30, 30);
        playerWorld.player().maxHp = playerWorld.player().hp = 1000;
        playerWorld.setPlayerPosition({10, 4});
        const int playerBoss = playerWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level50BossHp);
        playerWorld.startBossAreaForTesting(playerBoss);
        playerWorld.tick(600);
        QCOMPARE(playerWorld.player().hp, 950);
        QCOMPARE(playerWorld.player().poisonDps, 0);
        playerWorld.tick(1000);
        QCOMPARE(playerWorld.player().hp, 950);

        GameWorld allyWorld(30, 30);
        allyWorld.setPlayerPosition({2, 2});
        const int allyId = allyWorld.addAllyForTesting({10, 4});
        Unit &ally = allyWorld.allyByIdForTesting(allyId);
        ally.maxHp = ally.hp = 1000;
        const int allyBoss = allyWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level50BossHp);
        allyWorld.startBossAreaForTesting(allyBoss);
        allyWorld.tick(600);
        QCOMPARE(allyWorld.allyByIdForTesting(allyId).hp, 950);
        QCOMPARE(allyWorld.allyByIdForTesting(allyId).poisonDps, 0);
        allyWorld.tick(1000);
        QCOMPARE(allyWorld.allyByIdForTesting(allyId).hp, 950);
    }

    void onlyFinalBossDeathWinsAndFreezesElapsedTime()
    {
        GameWorld midBossWorld(30, 30);
        const int midBoss = midBossWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level50BossHp);
        midBossWorld.damageBossForTesting(
            midBoss, midBossWorld.player().id, BalanceConfig::level50BossHp);
        QVERIFY(!midBossWorld.isVictory());

        GameWorld finalBossWorld(30, 30);
        finalBossWorld.tick(1234);
        const int finalBoss = finalBossWorld.addBossForTesting(
            {10, 10}, BalanceConfig::level100BossHp);
        finalBossWorld.damageBossForTesting(
            finalBoss, finalBossWorld.player().id, BalanceConfig::level100BossHp);
        QVERIFY(finalBossWorld.isVictory());
        QCOMPARE(finalBossWorld.elapsedMs(), 1234);
        finalBossWorld.tick(1000);
        QCOMPARE(finalBossWorld.elapsedMs(), 1234);
    }

    void poisonCanDefeatFinalBossAndTriggerVictory()
    {
        GameWorld world(30, 30);
        const int finalBoss = world.addBossForTesting(
            {10, 10}, BalanceConfig::level100BossHp);
        Unit &boss = world.bossByIdForTesting(finalBoss);
        boss.hp = 1;
        boss.poisonDps = 25;
        boss.poisonRemainingMs = 5000;
        boss.poisonOwnerId = world.player().id;
        world.tick(1000);
        QVERIFY(world.isVictory());
        QVERIFY(world.bosses().empty());
    }

    void victoryStopsPiercingDashBeforePostVictoryTargets()
    {
        GameWorld world(30, 5);
        world.setPlayerPosition({2, 2});
        world.player().attackPower = 10;
        world.unlockSkillForTesting(CardEffect::UnlockDash);
        world.evolveForTesting(EvolutionId::PiercingLance);
        const int finalBoss = world.addBossForTesting(
            {8, 2}, BalanceConfig::level100BossHp);
        world.bossByIdForTesting(finalBoss).hp = 1;
        const int enemy = world.addEnemy({12, 2});
        const int enemyHp = world.enemyByIdForTesting(enemy).hp;

        QVERIFY(world.tryPlayerDash(Direction::Right));

        QVERIFY(world.isVictory());
        QCOMPARE(world.enemyByIdForTesting(enemy).hp, enemyHp);
        QCOMPARE(world.score(), std::int64_t(1));
    }
};

QTEST_MAIN(BossTest)
#include "tst_boss.moc"
