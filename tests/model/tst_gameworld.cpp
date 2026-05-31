#include <QtTest/QtTest>
#include <limits>

#include "controller/GameController.h"
#include "model/Direction.h"
#include "model/GameWorld.h"
#include "model/TileMap.h"
#include "model/Unit.h"

class GameWorldTest : public QObject
{
    Q_OBJECT

private slots:
    void pointsCompareAndAddGridOffsets()
    {
        const Point origin{2, 3};
        const Point same{2, 3};
        const Point different{3, 3};

        QVERIFY(!(origin != same));
        QVERIFY(origin != different);
        QCOMPARE(origin + Point({-1, 4}), Point({1, 7}));
    }

    void tileMapTreatsOutOfBoundsAsBlocked()
    {
        TileMap map(3, 2);

        QCOMPARE(map.width(), 3);
        QCOMPARE(map.height(), 2);
        QVERIFY(map.inBounds({0, 0}));
        QVERIFY(!map.inBounds({3, 0}));
        QVERIFY(!map.isPassable({3, 0}));
    }

    void tileMapInitializesCellsAsFloor()
    {
        TileMap map(2, 2);

        QCOMPARE(map.tileAt({0, 0}), TileType::Floor);
        QCOMPARE(map.tileAt({1, 0}), TileType::Floor);
        QCOMPARE(map.tileAt({0, 1}), TileType::Floor);
        QCOMPARE(map.tileAt({1, 1}), TileType::Floor);
    }

    void tileMapInvalidDimensionsCreateEmptyMap()
    {
        const QList<QPair<int, int>> invalidSizes = {
            {0, 5},
            {5, 0},
            {-1, 2},
            {2, -1},
            {std::numeric_limits<int>::min(), 2},
        };

        for (const auto &size : invalidSizes) {
            TileMap map(size.first, size.second);

            QCOMPARE(map.width(), 0);
            QCOMPARE(map.height(), 0);
            QVERIFY(!map.inBounds({0, 0}));
            QCOMPARE(map.tileAt({0, 0}), TileType::Stone);
            QVERIFY(!map.isPassable({0, 0}));
        }
    }

    void tileMapStoresStoneCells()
    {
        TileMap map(3, 3);

        QVERIFY(map.isPassable({1, 1}));
        map.setTile({1, 1}, TileType::Stone);

        QCOMPARE(map.tileAt({1, 1}), TileType::Stone);
        QVERIFY(!map.isPassable({1, 1}));
    }

    void directionsConvertToGridOffsets()
    {
        QCOMPARE(offsetFor(Direction::Up), Point({0, -1}));
        QCOMPARE(offsetFor(Direction::Down), Point({0, 1}));
        QCOMPARE(offsetFor(Direction::Left), Point({-1, 0}));
        QCOMPARE(offsetFor(Direction::Right), Point({1, 0}));
    }

    void defaultPlayerStatsMatchDesign()
    {
        Unit player = Unit::createPlayer(1, {10, 10});

        QCOMPARE(player.id, 1);
        QCOMPARE(player.type, UnitType::Player);
        QCOMPARE(player.position, Point({10, 10}));
        QCOMPARE(player.hp, 100);
        QCOMPARE(player.maxHp, 100);
        QCOMPARE(player.attackPower, 10);
        QCOMPARE(player.attackCooldownMs, 350);
        QCOMPARE(player.moveCooldownMs, 220);
        QCOMPARE(player.attackCooldownRemainingMs, 0);
        QCOMPARE(player.moveCooldownRemainingMs, 0);
        QCOMPARE(player.attackWindupRemainingMs, 0);
        QCOMPARE(player.attackState, AttackState::Ready);
        QCOMPARE(player.lifeStealPercent, 0.0);
    }

    void defaultEnemyStatsMatchDesign()
    {
        Unit enemy = Unit::createEnemy(2, {4, 5});

        QCOMPARE(enemy.id, 2);
        QCOMPARE(enemy.type, UnitType::Enemy);
        QCOMPARE(enemy.position, Point({4, 5}));
        QCOMPARE(enemy.hp, 20);
        QCOMPARE(enemy.maxHp, 20);
        QCOMPARE(enemy.attackPower, 3);
        QCOMPARE(enemy.attackCooldownMs, 900);
        QCOMPARE(enemy.moveCooldownMs, 500);
        QCOMPARE(enemy.attackCooldownRemainingMs, 0);
        QCOMPARE(enemy.moveCooldownRemainingMs, 0);
        QCOMPARE(enemy.attackWindupRemainingMs, 0);
        QCOMPARE(enemy.attackState, AttackState::Ready);
        QCOMPARE(enemy.lifeStealPercent, 0.0);
    }

    void playerCannotMoveIntoStone()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.map().setTile({3, 2}, TileType::Stone);

        const bool moved = world.tryPlayerAction(Direction::Right);

        QVERIFY(!moved);
        QCOMPARE(world.player().position, Point({2, 2}));
    }

    void playerMovesIntoPassableEmptyCellAndStartsCooldown()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});

        const bool moved = world.tryPlayerAction(Direction::Right);

        QVERIFY(moved);
        QCOMPARE(world.player().position, Point({3, 2}));
        QCOMPARE(world.player().moveCooldownRemainingMs, 220);
    }

    void playerMovementCooldownBlocksRepeatedMovement()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});

        QVERIFY(world.tryPlayerAction(Direction::Right));
        QVERIFY(!world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().position, Point({3, 2}));

        world.tick(220);
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.player().position, Point({4, 2}));
    }

    void playerAttacksEnemyInsteadOfMovingIntoEnemyCell()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});

        const bool acted = world.tryPlayerAction(Direction::Right);

        QVERIFY(acted);
        QCOMPARE(world.player().position, Point({2, 2}));
        QCOMPARE(world.enemies().front().hp, 10);
        QCOMPARE(world.player().attackCooldownRemainingMs, 350);
    }

    void playerAttackRecordsDirectionalCombatEvent()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        const int enemyId = world.addEnemy({3, 2});

        QVERIFY(!world.lastCombatEvent().has_value());
        QVERIFY(world.tryPlayerAction(Direction::Right));

        QVERIFY(world.lastCombatEvent().has_value());
        QCOMPARE(world.lastCombatEvent()->sequence, 1);
        QCOMPARE(world.lastCombatEvent()->attackerId, world.player().id);
        QCOMPARE(world.lastCombatEvent()->targetId, enemyId);
        QCOMPARE(world.lastCombatEvent()->attackerPosition, Point({2, 2}));
        QCOMPARE(world.lastCombatEvent()->targetPosition, Point({3, 2}));
        QCOMPARE(world.lastCombatEvent()->direction, Direction::Right);
    }

    void playerAttackCooldownBlocksRepeatedAttack()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});

        QVERIFY(world.tryPlayerAction(Direction::Right));
        const int sequenceAfterFirstAttack = world.lastCombatEvent()->sequence;
        QVERIFY(!world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.lastCombatEvent()->sequence, sequenceAfterFirstAttack);
        QCOMPARE(world.enemies().front().hp, 10);

        world.tick(350);
        QVERIFY(world.tryPlayerAction(Direction::Right));
        QCOMPARE(world.enemies().size(), size_t(0));
        QCOMPARE(world.tokens(), 1);
    }

    void deadEnemyIsRemovedOccupancyClearedAndTokenCountIncrements()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});

        QVERIFY(world.tryPlayerAction(Direction::Right));
        world.tick(350);
        QVERIFY(world.tryPlayerAction(Direction::Right));

        QVERIFY(world.enemies().empty());
        QVERIFY(!world.isOccupied({3, 2}));
        QVERIFY(!world.unitAt({3, 2}).has_value());
        QCOMPARE(world.tokens(), 1);
    }

    void lifeStealHealsFromActualDamageDealtAndClampsToMaxHp()
    {
        GameWorld actualDamageWorld(5, 5);
        actualDamageWorld.setPlayerPosition({2, 2});
        actualDamageWorld.player().hp = 70;
        actualDamageWorld.player().attackPower = 30;
        actualDamageWorld.player().lifeStealPercent = 1.0;
        actualDamageWorld.addEnemy({3, 2});

        QVERIFY(actualDamageWorld.tryPlayerAction(Direction::Right));
        QCOMPARE(actualDamageWorld.player().hp, 90);

        GameWorld clampedWorld(5, 5);
        clampedWorld.setPlayerPosition({2, 2});
        clampedWorld.player().hp = 99;
        clampedWorld.player().lifeStealPercent = 1.0;
        clampedWorld.addEnemy({3, 2});

        QVERIFY(clampedWorld.tryPlayerAction(Direction::Right));
        QCOMPARE(clampedWorld.player().hp, 100);
    }

    void enemyMovesTowardPlayerWhenMoveCooldownReady()
    {
        GameWorld world(7, 7);
        world.setPlayerPosition({2, 2});
        world.addEnemy({5, 2});

        world.tick(500);

        QCOMPARE(world.enemies().front().position, Point({4, 2}));
    }

    void enemyDoesNotMoveThroughStone()
    {
        GameWorld world(7, 7);
        world.setPlayerPosition({2, 2});
        world.addEnemy({5, 2});
        world.map().setTile({4, 2}, TileType::Stone);

        world.tick(500);

        QVERIFY(world.enemies().front().position != Point({4, 2}));
    }

    void enemyUsesAlternativeStepWhenBestDirectionIsBlocked()
    {
        GameWorld world(7, 7);
        world.setPlayerPosition({2, 2});
        world.addEnemy({5, 2});
        world.map().setTile({4, 2}, TileType::Stone);

        world.tick(500);

        QVERIFY(world.enemies().front().position == Point({5, 1}) || world.enemies().front().position == Point({5, 3}));
    }

    void enemyUsesAlternativeStepWhenBestDirectionIsOccupied()
    {
        GameWorld world(8, 5);
        world.setPlayerPosition({1, 2});
        world.addEnemy({5, 2});
        world.addEnemy({4, 2});

        world.tick(500);

        QVERIFY(world.enemies().front().position == Point({5, 1}) || world.enemies().front().position == Point({5, 3}));
    }

    void enemyUsesAlternativeStepWhenBestDirectionIsOccupiedButSidePathExists()
    {
        GameWorld world(8, 6);
        world.setPlayerPosition({2, 3});
        world.addEnemy({6, 3});
        world.addEnemy({5, 3});

        world.tick(500);

        QVERIFY(world.enemies().front().position == Point({6, 2}) || world.enemies().front().position == Point({6, 4}));
    }

    void adjacentEnemyDoesNotMoveAndStartsWindup()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});

        world.tick(500);

        QCOMPARE(world.enemies().front().position, Point({3, 2}));
        QCOMPARE(world.enemies().front().attackState, AttackState::WindingUp);
        QCOMPARE(world.enemies().front().attackWindupRemainingMs, 250);
    }

    void enemyWindupDamagesPlayerOnlyIfStillAdjacent()
    {
        GameWorld hitWorld(6, 5);
        hitWorld.setPlayerPosition({2, 2});
        const int enemyId = hitWorld.addEnemy({3, 2});

        hitWorld.tick(500);
        hitWorld.tick(250);

        QCOMPARE(hitWorld.player().hp, 97);
        QCOMPARE(hitWorld.enemies().front().attackCooldownRemainingMs, 900);
        QVERIFY(hitWorld.lastCombatEvent().has_value());
        QCOMPARE(hitWorld.lastCombatEvent()->attackerId, enemyId);
        QCOMPARE(hitWorld.lastCombatEvent()->targetId, hitWorld.player().id);
        QCOMPARE(hitWorld.lastCombatEvent()->direction, Direction::Left);

        GameWorld missWorld(6, 5);
        missWorld.setPlayerPosition({2, 2});
        missWorld.addEnemy({3, 2});

        missWorld.tick(500);
        missWorld.setPlayerPosition({1, 2});
        missWorld.tick(250);

        QCOMPARE(missWorld.player().hp, 100);
        QCOMPARE(missWorld.enemies().front().attackCooldownRemainingMs, 900);
        QVERIFY(!missWorld.lastCombatEvent().has_value());
    }

    void worldSpawnsEnemiesOutsideVisibleAreaOverTime()
    {
        GameWorld world(80, 80);
        world.setPlayerPosition({40, 40});

        const size_t before = world.enemies().size();
        world.tick(5000);

        QVERIFY(world.enemies().size() > before);
        const Unit &spawned = world.enemies().back();
        const int distance = std::abs(spawned.position.x - world.player().position.x)
                + std::abs(spawned.position.y - world.player().position.y);
        QVERIFY(distance >= 18);
    }

    void spawnedEnemiesScaleWithElapsedTime()
    {
        GameWorld earlyWorld(80, 80);
        earlyWorld.setPlayerPosition({40, 40});
        earlyWorld.tick(5000);
        const Unit early = earlyWorld.enemies().back();

        GameWorld lateWorld(80, 80);
        lateWorld.setPlayerPosition({40, 40});
        lateWorld.tick(65000);
        const Unit late = lateWorld.enemies().back();

        QVERIFY(late.maxHp > early.maxHp);
        QVERIFY(late.attackPower > early.attackPower);
    }

    void upgradeCostsIncreaseButAreCapped()
    {
        GameWorld world(10, 10);

        QCOMPARE(world.upgradeCost(UpgradeType::AttackPower), 3);
        world.addTokensForTesting(1000);
        for (int i = 0; i < 20; ++i) {
            QVERIFY(world.tryUpgrade(UpgradeType::AttackPower));
        }

        QCOMPARE(world.upgradeCost(UpgradeType::AttackPower), 25);
    }

    void playerCanSpendTokensToUpgradeAttributes()
    {
        GameWorld world(10, 10);
        world.addTokensForTesting(20);

        QVERIFY(world.tryUpgrade(UpgradeType::AttackPower));
        QCOMPARE(world.tokens(), 17);
        QCOMPARE(world.upgradeLevel(UpgradeType::AttackPower), 1);
        QCOMPARE(world.player().attackPower, 12);

        QVERIFY(world.tryUpgrade(UpgradeType::MaxHp));
        QCOMPARE(world.player().maxHp, 120);
        QCOMPARE(world.player().hp, 120);

        QVERIFY(world.tryUpgrade(UpgradeType::AttackSpeed));
        QCOMPARE(world.player().attackCooldownMs, 320);

        QVERIFY(world.tryUpgrade(UpgradeType::MoveSpeed));
        QCOMPARE(world.player().moveCooldownMs, 200);

        QVERIFY(world.tryUpgrade(UpgradeType::LifeSteal));
        QCOMPARE(world.player().lifeStealPercent, 0.05);
    }

    void upgradeFailsWhenTokensAreInsufficient()
    {
        GameWorld world(10, 10);

        QVERIFY(!world.tryUpgrade(UpgradeType::LifeSteal));
        QCOMPARE(world.upgradeLevel(UpgradeType::LifeSteal), 0);
        QCOMPARE(world.player().lifeStealPercent, 0.0);
    }

    void dashMovesPlayerUpToFiveCellsAndRecordsEvent()
    {
        GameWorld world(12, 5);
        world.setPlayerPosition({2, 2});

        QVERIFY(world.tryPlayerDash(Direction::Right));

        QCOMPARE(world.player().position, Point({7, 2}));
        QVERIFY(world.lastDashEvent().has_value());
        QCOMPARE(world.lastDashEvent()->startPosition, Point({2, 2}));
        QCOMPARE(world.lastDashEvent()->endPosition, Point({7, 2}));
        QCOMPARE(world.lastDashEvent()->direction, Direction::Right);
        QVERIFY(!world.lastDashEvent()->hitEnemy);
    }

    void dashStopsBeforeObstacle()
    {
        GameWorld world(12, 5);
        world.setPlayerPosition({2, 2});
        world.map().setTile({5, 2}, TileType::Stone);

        QVERIFY(world.tryPlayerDash(Direction::Right));

        QCOMPARE(world.player().position, Point({4, 2}));
    }

    void dashHitsEnemyForDoubleDamageAndStops()
    {
        GameWorld world(12, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({5, 2});

        QVERIFY(world.tryPlayerDash(Direction::Right));

        QCOMPARE(world.player().position, Point({4, 2}));
        QVERIFY(world.enemies().empty());
        QCOMPARE(world.tokens(), 1);
        QVERIFY(world.lastDashEvent()->hitEnemy);
        QVERIFY(world.lastCombatEvent().has_value());
        QCOMPARE(world.lastCombatEvent()->direction, Direction::Right);
    }

    void dashCooldownPreventsRepeatedDash()
    {
        GameWorld world(20, 5);
        world.setPlayerPosition({2, 2});

        QVERIFY(world.tryPlayerDash(Direction::Right));
        QVERIFY(!world.tryPlayerDash(Direction::Right));
        world.tick(1600);
        QVERIFY(world.tryPlayerDash(Direction::Right));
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
        const QVariantList units = controller.visibleUnits();
        for (const QVariant &entry : units) {
            if (entry.toMap().value("type").toString() == "enemy") {
                ++enemyCount;
            }
        }

        QVERIFY(enemyCount >= 8);
    }

    void controllerUsesLowerStoneDensityNearSpawn()
    {
        GameController controller;

        int stoneCount = 0;
        const QVariantList tiles = controller.visibleTiles(31, 21);
        for (const QVariant &entry : tiles) {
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
        const QVariantList sameTiles = sameSeed.visibleTiles(31, 21);
        const QVariantList differentTiles = differentSeed.visibleTiles(31, 21);

        QCOMPARE(firstTiles, sameTiles);
        QVERIFY(firstTiles != differentTiles);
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

        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        QVERIFY(world.tryPlayerAction(Direction::Right));

        const CombatEvent event = *world.lastCombatEvent();
        QCOMPARE(event.sequence, 1);
        QCOMPARE(event.direction, Direction::Right);
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
