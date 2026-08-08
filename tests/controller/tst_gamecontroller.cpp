#include <QtTest/QtTest>

#include "controller/GameController.h"
#include "controller/SnapshotMapper.h"
#include "model/core/Direction.h"
#include "model/world/GameWorld.h"

class GameControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void qmlFacingControllerContractSurvivesExtraction()
    {
        GameController controller(42u);
        const QMetaObject *meta = controller.metaObject();
        QVERIFY(meta->indexOfProperty("playerHp") >= 0);
        QVERIFY(meta->indexOfProperty("playerLevel") >= 0);
        QVERIFY(meta->indexOfProperty("playerDeathCount") >= 0);
        QVERIFY(meta->indexOfMethod("visibleTiles(int,int)") >= 0);
        QVERIFY(meta->indexOfMethod("visibleTilesAt(int,int,int,int)") >= 0);
        QVERIFY(meta->indexOfMethod("visibleUnits()") >= 0);
        QVERIFY(meta->indexOfMethod("respawn()") >= 0);
        QVERIFY(meta->indexOfMethod("skillStatus()") >= 0);
        QVERIFY(meta->indexOfMethod("lastRetributionEvent()") >= 0);
        QVERIFY(meta->indexOfProperty("victory") >= 0);
        QVERIFY(meta->indexOfProperty("experienceMultiplier") >= 0);
        QVERIFY(meta->indexOfProperty("elapsedMs") >= 0);
        QVERIFY(meta->indexOfMethod("startNewGame(double)") >= 0);
        QVERIFY(meta->indexOfMethod("topScores()") >= 0);
    }

    void controllerExposesPlayerHudValues()
    {
        GameController controller(0xC0FFEEu);
        QCOMPARE(controller.playerHp(), 300);
        QCOMPARE(controller.playerMaxHp(), 300);
        QCOMPARE(controller.playerTokens(), 0);
        QCOMPARE(controller.playerDeathCount(), 0);
        QVERIFY(!controller.victory());
        QCOMPARE(controller.experienceMultiplier(), 1.0);
    }

    void startingNewGameResetsRunAndAppliesExperienceMultiplier()
    {
        GameController controller(0xC0FFEEu);
        const int openingCardId = controller.skillUpgradeOptions().front().toMap().value("id").toInt();
        controller.chooseSkillUpgrade(openingCardId);
        controller.update(500);
        controller.startNewGame(2.5);

        QCOMPARE(controller.playerLevel(), 1);
        QCOMPARE(controller.score(), qint64(0));
        QCOMPARE(controller.playerDeathCount(), 0);
        QCOMPARE(controller.elapsedMs(), 0);
        QCOMPARE(controller.experienceMultiplier(), 2.5);
        QVERIFY(!controller.victory());
        QVERIFY(controller.upgradeChoicePending());
        QVERIFY(controller.topScores().size() <= 3);
    }

    void controllerMovesPlayerAndUpdatesCamera()
    {
        GameController controller(0xC0FFEEu);
        const int openingCardId = controller.skillUpgradeOptions().front().toMap().value("id").toInt();
        controller.chooseSkillUpgrade(openingCardId);
        const int beforeX = controller.cameraX();
        controller.moveRight();
        controller.update(400);
        controller.moveRight();
        QVERIFY(controller.cameraX() > beforeX);
    }

    void controllerSeedsReducedInitialEnemyCount()
    {
        GameController controller(0xC0FFEEu);
        int enemyCount = 0;
        for (const QVariant &entry : controller.visibleUnits()) {
            if (entry.toMap().value("type").toString() == "enemy") {
                ++enemyCount;
            }
        }
        QCOMPARE(enemyCount, 20);
    }

    void controllerUsesLowerStoneDensityNearSpawn()
    {
        GameController controller(0xC0FFEEu);
        int stoneCount = 0;
        for (const QVariant &entry : controller.visibleTiles(31, 21)) {
            if (entry.toMap().value("type").toString() == "stone") {
                ++stoneCount;
            }
        }
        QVERIFY(stoneCount < 70);
    }

    void mapGenerationIsSeededButNotPatternLocked()
    {
        GameController first(1234);
        GameController sameSeed(1234);
        GameController differentSeed(5678);
        const QVariantList firstTiles = first.visibleTiles(31, 21);
        QCOMPARE(firstTiles, sameSeed.visibleTiles(31, 21));
        QVERIFY(firstTiles != differentSeed.visibleTiles(31, 21));
    }

    void controllerSnapshotsExposeWorldCoordinatesForAnimation()
    {
        GameController controller(0xC0FFEEu);
        const QVariantMap tile = controller.visibleTiles(1, 1).front().toMap();
        QVERIFY(tile.contains("worldX"));
        QVERIFY(tile.contains("worldY"));
        const QVariantMap unit = controller.visibleUnits().front().toMap();
        QVERIFY(unit.contains("id"));
        QVERIFY(unit.contains("worldX"));
        QVERIFY(unit.contains("worldY"));
    }

    void controllerCanFetchTilesAroundRenderedCamera()
    {
        GameController controller(0xC0FFEEu);
        const QVariantMap centered = controller.visibleTilesAt(12, 34, 1, 1).front().toMap();
        QCOMPARE(centered.value("worldX").toInt(), 12);
        QCOMPARE(centered.value("worldY").toInt(), 34);
    }

    void controllerExposesLatestCombatEventForAttackAnimation()
    {
        GameController controller(0xC0FFEEu);
        QVERIFY(controller.lastCombatEvent().isEmpty());
        QVERIFY(controller.lastDeathEvent().isEmpty());

        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));
        const CombatEvent event = *world.lastCombatEvent();
        QCOMPARE(event.sequence, 1);
        QCOMPARE(event.direction, Direction::Right);
    }

    void mapperExposesRetributionOnlyWhenTheBlockTriggers()
    {
        GameWorld world(10, 10);
        world.unlockSkillForTesting(CardEffect::UnlockRetribution);
        const int attackerId = world.addEnemy({3, 2});
        QVERIFY(SnapshotMapper::retributionEvent(world).isEmpty());

        world.damagePlayerForTesting(attackerId, 10);
        const QVariantMap event = SnapshotMapper::retributionEvent(world);
        QCOMPARE(event.value("sequence").toInt(), 1);
        QCOMPARE(event.value("attackerId").toInt(), attackerId);
        QCOMPARE(event.value("playerWorldX").toInt(), world.player().position.x);
        QCOMPARE(event.value("attackerWorldX").toInt(), 3);

        world.damagePlayerForTesting(attackerId, 10);
        QCOMPARE(SnapshotMapper::retributionEvent(world).value("sequence").toInt(), 1);
    }

    void controllerExposesProgressionAndSkillStatus()
    {
        GameController controller(0xC0FFEEu);
        QCOMPARE(controller.playerLevel(), 1);
        QCOMPARE(controller.playerExperience(), 0);
        QVERIFY(controller.playerExperienceToNextLevel() > 0);
        QVERIFY(!controller.playerDead());
        QVERIFY(controller.upgradeChoicePending());
        QCOMPARE(controller.skillUpgradeOptions().size(), 3);
        const QVariantMap status = controller.skillStatus();
        QVERIFY(status.value("dashCooldownMs").toInt() > 0);
        QVERIFY(status.value("explosionCooldownMs").toInt() > 0);
        QVERIFY(status.value("retributionCooldownMs").toInt() > 0);
        QCOMPARE(status.value("retributionCooldownRemainingMs").toInt(), 0);
        QVERIFY(!status.value("retributionReady").toBool());
    }

    void controllerPublishesScoreAndBossSnapshots()
    {
        GameController controller(42u);
        QVERIFY(controller.metaObject()->indexOfProperty("score") >= 0);

        GameWorld world(30, 30);
        world.addAllyForTesting({5, 5});
        world.addBossForTesting({10, 10}, 1000);
        const QVariantList units = SnapshotMapper::visibleUnits(world, 15, 15);
        bool allyFound = false;
        bool bossFound = false;
        for (const QVariant &entry : units) {
            const QVariantMap unit = entry.toMap();
            if (unit.value("type") == "ally") allyFound = unit.value("faction") == "player";
            if (unit.value("type") == "boss") bossFound = unit.value("footprintSize").toInt() == 3;
        }
        QVERIFY(allyFound);
        QVERIFY(bossFound);
        QCOMPARE(SnapshotMapper::activeBoss(world).value("maxHp").toInt(), 1000);
    }

    void mapperPublishesEvolutionNamesAndWarnings()
    {
        GameWorld world(30, 30);
        world.evolveForTesting(EvolutionId::PiercingLance);
        const int id = world.addBossForTesting({10, 10}, 1000);
        world.startBossAreaForTesting(id);
        QCOMPARE(SnapshotMapper::skillStatus(world).value("dashName").toString(), QString("贯穿之枪"));
        QVERIFY(!SnapshotMapper::bossAttackTelegraphs(world).isEmpty());
    }
};

QTEST_MAIN(GameControllerTest)
#include "tst_gamecontroller.moc"
