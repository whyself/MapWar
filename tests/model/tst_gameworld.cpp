#include <QtTest/QtTest>

#include "model/Direction.h"
#include "model/TileMap.h"
#include "model/Unit.h"

class GameWorldTest : public QObject
{
    Q_OBJECT

private slots:
    void tileMapTreatsOutOfBoundsAsBlocked()
    {
        TileMap map(3, 2);

        QVERIFY(map.inBounds({0, 0}));
        QVERIFY(!map.inBounds({3, 0}));
        QVERIFY(!map.isPassable({3, 0}));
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
        QCOMPARE(player.attackCooldownMs, 600);
        QCOMPARE(player.moveCooldownMs, 400);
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
        QCOMPARE(enemy.lifeStealPercent, 0.0);
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
