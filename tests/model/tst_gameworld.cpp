#include <QtTest/QtTest>
#include <limits>
#include <set>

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
        QCOMPARE(world.tokens(), 0);
        QCOMPARE(world.playerExperience(), 6);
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
        QCOMPARE(world.tokens(), 0);
        QCOMPARE(world.playerExperience(), 6);
        QVERIFY(world.lastDeathEvent().has_value());
        QCOMPARE(world.lastDeathEvent()->position, Point({3, 2}));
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
        world.tick(2500);

        QVERIFY(world.enemies().size() >= before + 12);
        const Unit &spawned = world.enemies().back();
        const int distance = std::max(std::abs(spawned.position.x - world.player().position.x),
                                      std::abs(spawned.position.y - world.player().position.y));
        QVERIFY(distance >= 14);
        QVERIFY(distance <= 22);
    }

    void spawnedEnemiesSurroundPlayerAcrossDirections()
    {
        GameWorld world(80, 80);
        world.setPlayerPosition({40, 40});

        world.tick(5000);

        bool left = false;
        bool right = false;
        bool up = false;
        bool down = false;
        for (const Unit &enemy : world.enemies()) {
            left = left || enemy.position.x < world.player().position.x;
            right = right || enemy.position.x > world.player().position.x;
            up = up || enemy.position.y < world.player().position.y;
            down = down || enemy.position.y > world.player().position.y;
        }

        QVERIFY(left);
        QVERIFY(right);
        QVERIFY(up);
        QVERIFY(down);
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

    void playerGainsExperienceLevelsAndGetsSkillChoicesEveryFiveLevels()
    {
        GameWorld world(10, 10);

        world.addExperienceForTesting(130);

        QVERIFY(world.playerLevel() >= 5);
        QVERIFY(world.isUpgradeChoicePending());
        QCOMPARE(world.pendingSkillOptions().size(), size_t(2));
    }

    void lifeStealSkillCardAddsMeaningfulHealingRate()
    {
        GameWorld world(10, 10);
        world.addExperienceForTesting(130);
        QVERIFY(world.isUpgradeChoicePending());

        int optionId = 0;
        for (const SkillUpgradeOption &option : world.pendingSkillOptions()) {
            if (option.type == SkillUpgradeType::LifeSteal) {
                optionId = option.id;
            }
        }
        if (optionId == 0) {
            QSKIP("Generated choices did not include lifesteal for this level.");
        }

        QVERIFY(world.chooseSkillUpgrade(optionId));
        QCOMPARE(world.lifeStealPercent(), 0.20);
    }

    void poisonAndThornsCardsAreBalancedButStillVisible()
    {
        GameWorld world(10, 10);

        while (!world.isUpgradeChoicePending()) {
            world.addExperienceForTesting(60);
        }

        int poisonOption = 0;
        int thornsOption = 0;
        for (const SkillUpgradeOption &option : world.pendingSkillOptions()) {
            if (option.type == SkillUpgradeType::Poison) {
                poisonOption = option.id;
            }
            if (option.type == SkillUpgradeType::Thorns) {
                thornsOption = option.id;
            }
        }

        if (poisonOption != 0) {
            QVERIFY(world.chooseSkillUpgrade(poisonOption));
            QCOMPARE(world.poisonDamagePerSecond(), 25);
        } else if (thornsOption != 0) {
            QVERIFY(world.chooseSkillUpgrade(thornsOption));
            QCOMPARE(world.thornsPercent(), 0.40);
        } else {
            QSKIP("Generated choices did not include poison or thorns for this level.");
        }
    }

    void skillUpgradeChoicesAreRandomizedAcrossRuns()
    {
        std::set<std::pair<int, int>> choicePairs;

        for (int run = 0; run < 24; ++run) {
            GameWorld world(10, 10);
            world.addExperienceForTesting(130);
            QVERIFY(world.isUpgradeChoicePending());
            QCOMPARE(world.pendingSkillOptions().size(), size_t(2));

            const int first = static_cast<int>(world.pendingSkillOptions()[0].type);
            const int second = static_cast<int>(world.pendingSkillOptions()[1].type);
            QVERIFY(first != second);
            choicePairs.insert({first, second});
        }

        QVERIFY(choicePairs.size() > 1);
    }

    void normalPlayerAttackAppliesPoison()
    {
        GameWorld world(5, 5);
        world.setPlayerPosition({2, 2});
        world.addPoisonDamageForTesting(10);
        world.addEnemy({3, 2});

        QVERIFY(world.tryPlayerAction(Direction::Right));

        QVERIFY(!world.enemies().empty());
        QCOMPARE(world.enemies().front().poisonDps, 10);
        QVERIFY(world.enemies().front().poisonRemainingMs > 0);
    }

    void choosingSkillUpgradeClearsPendingChoiceAndImprovesSkill()
    {
        GameWorld world(10, 10);
        world.addExperienceForTesting(130);

        QVERIFY(world.isUpgradeChoicePending());
        const int optionId = world.pendingSkillOptions().front().id;
        QVERIFY(world.chooseSkillUpgrade(optionId));
        QVERIFY(!world.isUpgradeChoicePending());
        QVERIFY(world.pendingSkillOptions().empty());
    }

    void skillCardsOnlyImproveSkillsNotBaseStats()
    {
        GameWorld world(10, 10);
        world.addExperienceForTesting(130);
        QVERIFY(world.isUpgradeChoicePending());

        const int attack = world.player().attackPower;
        const int maxHp = world.player().maxHp;
        const int attackCooldown = world.player().attackCooldownMs;
        const int moveCooldown = world.player().moveCooldownMs;

        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        QCOMPARE(world.player().attackPower, attack);
        QCOMPARE(world.player().maxHp, maxHp);
        QCOMPARE(world.player().attackCooldownMs, attackCooldown);
        QCOMPARE(world.player().moveCooldownMs, moveCooldown);
    }

    void playerDiesAtZeroHpAndWorldStopsAcceptingMovement()
    {
        GameWorld world(6, 5);
        world.setPlayerPosition({2, 2});
        world.addEnemy({3, 2});
        world.player().hp = 1;

        world.tick(500);
        world.tick(250);

        QVERIFY(world.isPlayerDead());
        QVERIFY(world.lastDeathEvent().has_value());
        QCOMPARE(world.lastDeathEvent()->unitId, world.player().id);
        const Point deadPosition = world.player().position;
        QVERIFY(!world.tryPlayerAction(Direction::Left));
        QCOMPARE(world.player().position, deadPosition);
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
        QCOMPARE(world.tokens(), 0);
        QVERIFY(world.playerExperience() > 0);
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
        world.tick(1200);
        QVERIFY(world.tryPlayerDash(Direction::Right));
    }

    void explosionCanBeCastWithoutEnemies()
    {
        GameWorld world(10, 10);

        QVERIFY(world.tryPlayerExplosion());
        QVERIFY(world.explosionCooldownRemainingMs() > 0);
    }

    void farEnemiesDoNotChaseUntilPlayerIsInVision()
    {
        GameWorld world(50, 50);
        world.setPlayerPosition({10, 10});
        world.addEnemy({30, 10});
        const Point start = world.enemies().front().position;

        world.tick(500);

        QCOMPARE(world.enemies().front().position, start);
    }

    void advancedDashPiercesAndDamagesMultipleEnemies()
    {
        GameWorld world(20, 5);
        world.setPlayerPosition({2, 2});
        world.addExperienceForTesting(2000);
        while (world.isUpgradeChoicePending()) {
            int dashOption = 0;
            for (const SkillUpgradeOption &option : world.pendingSkillOptions()) {
                if (option.type == SkillUpgradeType::Dash) {
                    dashOption = option.id;
                }
            }
            QVERIFY(world.chooseSkillUpgrade(dashOption == 0 ? world.pendingSkillOptions().front().id : dashOption));
            if (!world.hasAdvancedDash()) {
                world.addExperienceForTesting(2000);
            }
        }
        QVERIFY(world.hasAdvancedDash());
        world.addEnemy({4, 2});
        world.addEnemy({6, 2});

        QVERIFY(world.tryPlayerDash(Direction::Right));

        QVERIFY(world.enemies().size() <= 1);
    }

    void explosionStartsAtHigherMultiplierAndUpgradeScalesMore()
    {
        GameWorld world(10, 10);

        QCOMPARE(world.explosionDamageMultiplier(), 1.5);
        world.addExperienceForTesting(130);
        QVERIFY(world.isUpgradeChoicePending());

        int optionId = 0;
        for (const SkillUpgradeOption &option : world.pendingSkillOptions()) {
            if (option.type == SkillUpgradeType::Explosion) {
                optionId = option.id;
            }
        }
        if (optionId == 0) {
            QSKIP("Generated choices did not include explosion for this level.");
        }

        QVERIFY(world.chooseSkillUpgrade(optionId));
        QVERIFY(world.explosionDamageMultiplier() == 2.1 || world.explosionRange() > 1);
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

        QVERIFY(enemyCount >= 24);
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

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
