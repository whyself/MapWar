#include <QtTest/QtTest>

#include "controller/GameController.h"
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
        QVERIFY(meta->indexOfMethod("visibleTiles(int,int)") >= 0);
        QVERIFY(meta->indexOfMethod("visibleUnits()") >= 0);
        QVERIFY(meta->indexOfMethod("skillStatus()") >= 0);
    }

    void controllerExposesPlayerHudValues()
    {
        GameController controller;
        QCOMPARE(controller.playerHp(), 100);
        QCOMPARE(controller.playerMaxHp(), 100);
        QCOMPARE(controller.playerTokens(), 0);
    }

    void controllerMovesPlayerAndUpdatesCamera()
    {
        GameController controller;
        const int beforeX = controller.cameraX();
        controller.moveRight();
        controller.update(400);
        controller.moveRight();
        QVERIFY(controller.cameraX() > beforeX);
    }

    void controllerSeedsMoreEnemiesForPrototypePressure()
    {
        GameController controller;
        int enemyCount = 0;
        for (const QVariant &entry : controller.visibleUnits()) {
            if (entry.toMap().value("type").toString() == "enemy") {
                ++enemyCount;
            }
        }
        QVERIFY(enemyCount >= 24);
    }

    void controllerUsesLowerStoneDensityNearSpawn()
    {
        GameController controller;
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
        GameController controller;
        const QVariantMap tile = controller.visibleTiles(1, 1).front().toMap();
        QVERIFY(tile.contains("worldX"));
        QVERIFY(tile.contains("worldY"));
        const QVariantMap unit = controller.visibleUnits().front().toMap();
        QVERIFY(unit.contains("id"));
        QVERIFY(unit.contains("worldX"));
        QVERIFY(unit.contains("worldY"));
    }

    void controllerExposesLatestCombatEventForAttackAnimation()
    {
        GameController controller;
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

    void controllerExposesProgressionAndSkillStatus()
    {
        GameController controller;
        QCOMPARE(controller.playerLevel(), 1);
        QCOMPARE(controller.playerExperience(), 0);
        QVERIFY(controller.playerExperienceToNextLevel() > 0);
        QVERIFY(!controller.playerDead());
        QVERIFY(!controller.upgradeChoicePending());
        const QVariantMap status = controller.skillStatus();
        QVERIFY(status.value("dashCooldownMs").toInt() > 0);
        QVERIFY(status.value("explosionCooldownMs").toInt() > 0);
    }
};

QTEST_MAIN(GameControllerTest)
#include "tst_gamecontroller.moc"
