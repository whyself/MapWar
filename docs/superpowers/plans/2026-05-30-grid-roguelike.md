# Grid Roguelike Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build the first playable Qt 6 C++/QML grid roguelike prototype described in `docs/superpowers/specs/2026-05-30-grid-roguelike-design.md`.

**Architecture:** Keep game rules in C++ model classes, expose a thin C++ `GameController` to QML, and keep QML as the view/input layer. Use TDD for model behavior before wiring the UI.

**Tech Stack:** C++17, Qt 6 Core/Quick/QML/Test, CMake, Qt Quick Controls.

---

## File Structure

- `CMakeLists.txt`: root Qt/CMake project, app target, test target, QML module setup.
- `src/main.cpp`: application entry point and QML engine setup.
- `src/model/Direction.h`: direction enum and grid offset helper.
- `src/model/Point.h`: simple grid coordinate type.
- `src/model/TileMap.h`, `src/model/TileMap.cpp`: finite passability grid.
- `src/model/Unit.h`, `src/model/Unit.cpp`: shared player/enemy data and cooldown helpers.
- `src/model/GameWorld.h`, `src/model/GameWorld.cpp`: owns map, units, occupancy, player commands, enemy update loop.
- `src/model/CombatSystem.h`, `src/model/CombatSystem.cpp`: damage, death, token reward, life steal.
- `src/model/EnemyAiSystem.h`, `src/model/EnemyAiSystem.cpp`: local greedy enemy movement and wind-up attacks.
- `src/controller/GameController.h`, `src/controller/GameController.cpp`: QObject API for QML and update timer bridge.
- `src/view/Main.qml`: window, input handling, HUD, map canvas.
- `tests/CMakeLists.txt`: test target setup if kept separate, or included from root CMake.
- `tests/model/tst_gameworld.cpp`: Qt Test model behavior tests.

## Task 1: Initialize Qt Project Skeleton

**Files:**
- Create: `CMakeLists.txt`
- Create: `src/main.cpp`
- Create: `src/view/Main.qml`
- Create: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Initialize git repository**

Run:

```powershell
git init
```

Expected: repository initialized in `D:\Projects\MapWar`.

- [ ] **Step 2: Write a failing smoke test**

Create `tests/model/tst_gameworld.cpp`:

```cpp
#include <QtTest/QtTest>

class GameWorldTest : public QObject
{
    Q_OBJECT

private slots:
    void projectSkeletonCompiles()
    {
        QVERIFY2(false, "Replace skeleton failure once the Qt test target builds.");
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
```

- [ ] **Step 3: Add minimal CMake and app files**

Create `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.21)

project(MapWar VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Test)

qt_add_executable(MapWar
    src/main.cpp
)

qt_add_qml_module(MapWar
    URI MapWar
    VERSION 1.0
    QML_FILES
        src/view/Main.qml
)

target_link_libraries(MapWar
    PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
)

enable_testing()

qt_add_executable(MapWarTests
    tests/model/tst_gameworld.cpp
)

target_link_libraries(MapWarTests
    PRIVATE
        Qt6::Core
        Qt6::Test
)

add_test(NAME MapWarTests COMMAND MapWarTests)
```

Create `src/main.cpp`:

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.loadFromModule("MapWar", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
```

Create `src/view/Main.qml`:

```qml
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    Rectangle {
        anchors.fill: parent
        color: "#1d2420"

        Text {
            anchors.centerIn: parent
            color: "white"
            text: "MapWar"
            font.pixelSize: 32
        }
    }
}
```

- [ ] **Step 4: Configure and run the failing test**

Run:

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: build succeeds, `MapWarTests` fails with `Replace skeleton failure once the Qt test target builds.`

- [ ] **Step 5: Make the smoke test pass**

Modify `tests/model/tst_gameworld.cpp`:

```cpp
#include <QtTest/QtTest>

class GameWorldTest : public QObject
{
    Q_OBJECT

private slots:
    void projectSkeletonCompiles()
    {
        QVERIFY(true);
    }
};

QTEST_MAIN(GameWorldTest)
#include "tst_gameworld.moc"
```

- [ ] **Step 6: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 7: Commit**

Run:

```powershell
git add CMakeLists.txt src/main.cpp src/view/Main.qml tests/model/tst_gameworld.cpp docs/superpowers/specs/2026-05-30-grid-roguelike-design.md docs/superpowers/plans/2026-05-30-grid-roguelike.md
git commit -m "chore: initialize qt grid roguelike project"
```

## Task 2: Add TileMap, Point, Direction, And Unit Basics

**Files:**
- Create: `src/model/Point.h`
- Create: `src/model/Direction.h`
- Create: `src/model/TileMap.h`
- Create: `src/model/TileMap.cpp`
- Create: `src/model/Unit.h`
- Create: `src/model/Unit.cpp`
- Modify: `CMakeLists.txt`
- Modify: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Replace the smoke test with failing model basics tests**

Modify `tests/model/tst_gameworld.cpp`:

```cpp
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
```

- [ ] **Step 2: Run tests to verify they fail**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: compilation fails because `Point.h`, `Direction.h`, `TileMap.h`, and `Unit.h` do not exist.

- [ ] **Step 3: Implement minimal model basics**

Create `src/model/Point.h`:

```cpp
#pragma once

struct Point
{
    int x = 0;
    int y = 0;

    friend bool operator==(const Point &left, const Point &right)
    {
        return left.x == right.x && left.y == right.y;
    }

    friend bool operator!=(const Point &left, const Point &right)
    {
        return !(left == right);
    }
};

inline Point operator+(const Point &left, const Point &right)
{
    return {left.x + right.x, left.y + right.y};
}
```

Create `src/model/Direction.h`:

```cpp
#pragma once

#include "Point.h"

enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

inline Point offsetFor(Direction direction)
{
    switch (direction) {
    case Direction::Up:
        return {0, -1};
    case Direction::Down:
        return {0, 1};
    case Direction::Left:
        return {-1, 0};
    case Direction::Right:
        return {1, 0};
    }
    return {0, 0};
}
```

Create `src/model/TileMap.h`:

```cpp
#pragma once

#include <vector>

#include "Point.h"

enum class TileType
{
    Floor,
    Stone
};

class TileMap
{
public:
    TileMap(int width, int height);

    int width() const;
    int height() const;
    bool inBounds(Point point) const;
    TileType tileAt(Point point) const;
    void setTile(Point point, TileType type);
    bool isPassable(Point point) const;

private:
    int m_width = 0;
    int m_height = 0;
    std::vector<TileType> m_tiles;
};
```

Create `src/model/TileMap.cpp`:

```cpp
#include "TileMap.h"

TileMap::TileMap(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_tiles(static_cast<size_t>(width * height), TileType::Floor)
{
}

int TileMap::width() const
{
    return m_width;
}

int TileMap::height() const
{
    return m_height;
}

bool TileMap::inBounds(Point point) const
{
    return point.x >= 0 && point.y >= 0 && point.x < m_width && point.y < m_height;
}

TileType TileMap::tileAt(Point point) const
{
    if (!inBounds(point)) {
        return TileType::Stone;
    }
    return m_tiles[static_cast<size_t>(point.y * m_width + point.x)];
}

void TileMap::setTile(Point point, TileType type)
{
    if (!inBounds(point)) {
        return;
    }
    m_tiles[static_cast<size_t>(point.y * m_width + point.x)] = type;
}

bool TileMap::isPassable(Point point) const
{
    return tileAt(point) == TileType::Floor;
}
```

Create `src/model/Unit.h`:

```cpp
#pragma once

#include "Point.h"

enum class UnitType
{
    Player,
    Enemy
};

enum class AttackState
{
    Ready,
    WindingUp,
    CoolingDown
};

struct Unit
{
    int id = 0;
    UnitType type = UnitType::Enemy;
    Point position;
    int hp = 1;
    int maxHp = 1;
    int attackPower = 1;
    int attackCooldownMs = 1000;
    int moveCooldownMs = 1000;
    int attackCooldownRemainingMs = 0;
    int moveCooldownRemainingMs = 0;
    int attackWindupRemainingMs = 0;
    double lifeStealPercent = 0.0;
    AttackState attackState = AttackState::Ready;

    static Unit createPlayer(int id, Point position);
    static Unit createEnemy(int id, Point position);
};
```

Create `src/model/Unit.cpp`:

```cpp
#include "Unit.h"

Unit Unit::createPlayer(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.type = UnitType::Player;
    unit.position = position;
    unit.hp = 100;
    unit.maxHp = 100;
    unit.attackPower = 10;
    unit.attackCooldownMs = 600;
    unit.moveCooldownMs = 400;
    unit.lifeStealPercent = 0.0;
    return unit;
}

Unit Unit::createEnemy(int id, Point position)
{
    Unit unit;
    unit.id = id;
    unit.type = UnitType::Enemy;
    unit.position = position;
    unit.hp = 20;
    unit.maxHp = 20;
    unit.attackPower = 3;
    unit.attackCooldownMs = 900;
    unit.moveCooldownMs = 500;
    unit.lifeStealPercent = 0.0;
    return unit;
}
```

Modify `CMakeLists.txt` by adding model sources to both targets and include directories:

```cmake
set(MAPWAR_MODEL_SOURCES
    src/model/TileMap.cpp
    src/model/Unit.cpp
)

qt_add_executable(MapWar
    src/main.cpp
    ${MAPWAR_MODEL_SOURCES}
)

target_include_directories(MapWar PRIVATE src)

qt_add_executable(MapWarTests
    tests/model/tst_gameworld.cpp
    ${MAPWAR_MODEL_SOURCES}
)

target_include_directories(MapWarTests PRIVATE src)
```

- [ ] **Step 4: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

Run:

```powershell
git add CMakeLists.txt src/model tests/model/tst_gameworld.cpp
git commit -m "feat: add grid and unit model basics"
```

## Task 3: Implement GameWorld Player Movement And Occupancy

**Files:**
- Create: `src/model/GameWorld.h`
- Create: `src/model/GameWorld.cpp`
- Modify: `CMakeLists.txt`
- Modify: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Add failing player movement tests**

Append these private slots to `GameWorldTest`:

```cpp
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
    QCOMPARE(world.player().moveCooldownRemainingMs, 400);
}

void playerMovementCooldownBlocksRepeatedMovement()
{
    GameWorld world(5, 5);
    world.setPlayerPosition({2, 2});

    QVERIFY(world.tryPlayerAction(Direction::Right));
    QVERIFY(!world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.player().position, Point({3, 2}));

    world.tick(400);
    QVERIFY(world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.player().position, Point({4, 2}));
}
```

Also include the header near the top:

```cpp
#include "model/GameWorld.h"
```

- [ ] **Step 2: Run tests to verify they fail**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: compilation fails because `GameWorld.h` does not exist.

- [ ] **Step 3: Implement minimal GameWorld movement**

Create `src/model/GameWorld.h`:

```cpp
#pragma once

#include <optional>
#include <unordered_map>
#include <vector>

#include "Direction.h"
#include "TileMap.h"
#include "Unit.h"

struct PointKey
{
    size_t operator()(const Point &point) const
    {
        return static_cast<size_t>((point.x * 73856093) ^ (point.y * 19349663));
    }
};

class GameWorld
{
public:
    GameWorld(int width, int height);

    TileMap &map();
    const TileMap &map() const;
    Unit &player();
    const Unit &player() const;
    const std::vector<Unit> &enemies() const;
    int tokens() const;

    void setPlayerPosition(Point position);
    int addEnemy(Point position);
    bool tryPlayerAction(Direction direction);
    void tick(int deltaMs);
    std::optional<int> unitAt(Point position) const;
    bool isOccupied(Point position) const;

private:
    void rebuildOccupancy();
    void reduceCooldowns(Unit &unit, int deltaMs);

    TileMap m_map;
    Unit m_player;
    std::vector<Unit> m_enemies;
    int m_nextUnitId = 2;
    int m_tokens = 0;
    std::unordered_map<Point, int, PointKey> m_occupancy;
};
```

Create `src/model/GameWorld.cpp`:

```cpp
#include "GameWorld.h"

#include <algorithm>

GameWorld::GameWorld(int width, int height)
    : m_map(width, height)
    , m_player(Unit::createPlayer(1, {width / 2, height / 2}))
{
    rebuildOccupancy();
}

TileMap &GameWorld::map()
{
    return m_map;
}

const TileMap &GameWorld::map() const
{
    return m_map;
}

Unit &GameWorld::player()
{
    return m_player;
}

const Unit &GameWorld::player() const
{
    return m_player;
}

const std::vector<Unit> &GameWorld::enemies() const
{
    return m_enemies;
}

int GameWorld::tokens() const
{
    return m_tokens;
}

void GameWorld::setPlayerPosition(Point position)
{
    m_player.position = position;
    rebuildOccupancy();
}

int GameWorld::addEnemy(Point position)
{
    const int id = m_nextUnitId++;
    m_enemies.push_back(Unit::createEnemy(id, position));
    rebuildOccupancy();
    return id;
}

bool GameWorld::tryPlayerAction(Direction direction)
{
    const Point target = m_player.position + offsetFor(direction);
    if (!m_map.isPassable(target) || isOccupied(target)) {
        return false;
    }
    if (m_player.moveCooldownRemainingMs > 0) {
        return false;
    }

    m_player.position = target;
    m_player.moveCooldownRemainingMs = m_player.moveCooldownMs;
    rebuildOccupancy();
    return true;
}

void GameWorld::tick(int deltaMs)
{
    reduceCooldowns(m_player, deltaMs);
    for (Unit &enemy : m_enemies) {
        reduceCooldowns(enemy, deltaMs);
    }
}

std::optional<int> GameWorld::unitAt(Point position) const
{
    const auto found = m_occupancy.find(position);
    if (found == m_occupancy.end()) {
        return std::nullopt;
    }
    return found->second;
}

bool GameWorld::isOccupied(Point position) const
{
    return unitAt(position).has_value();
}

void GameWorld::rebuildOccupancy()
{
    m_occupancy.clear();
    m_occupancy[m_player.position] = m_player.id;
    for (const Unit &enemy : m_enemies) {
        m_occupancy[enemy.position] = enemy.id;
    }
}

void GameWorld::reduceCooldowns(Unit &unit, int deltaMs)
{
    unit.moveCooldownRemainingMs = std::max(0, unit.moveCooldownRemainingMs - deltaMs);
    unit.attackCooldownRemainingMs = std::max(0, unit.attackCooldownRemainingMs - deltaMs);
    unit.attackWindupRemainingMs = std::max(0, unit.attackWindupRemainingMs - deltaMs);
}
```

Add `src/model/GameWorld.cpp` to `MAPWAR_MODEL_SOURCES` in `CMakeLists.txt`.

- [ ] **Step 4: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

Run:

```powershell
git add CMakeLists.txt src/model/GameWorld.* tests/model/tst_gameworld.cpp
git commit -m "feat: add player movement and occupancy"
```

## Task 4: Add Player Attacks, Damage, Death, Tokens, And Life Steal

**Files:**
- Create: `src/model/CombatSystem.h`
- Create: `src/model/CombatSystem.cpp`
- Modify: `src/model/GameWorld.h`
- Modify: `src/model/GameWorld.cpp`
- Modify: `CMakeLists.txt`
- Modify: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Add failing combat tests**

Append these private slots:

```cpp
void playerAttacksEnemyInsteadOfMovingIntoEnemyCell()
{
    GameWorld world(5, 5);
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});

    const bool acted = world.tryPlayerAction(Direction::Right);

    QVERIFY(acted);
    QCOMPARE(world.player().position, Point({2, 2}));
    QCOMPARE(world.enemies().front().hp, 10);
    QCOMPARE(world.player().attackCooldownRemainingMs, 600);
}

void playerAttackCooldownBlocksRepeatedAttack()
{
    GameWorld world(5, 5);
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});

    QVERIFY(world.tryPlayerAction(Direction::Right));
    QVERIFY(!world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.enemies().front().hp, 10);

    world.tick(600);
    QVERIFY(world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.enemies().size(), size_t(0));
    QCOMPARE(world.tokens(), 1);
}

void deadEnemyIsRemovedAndGrantsToken()
{
    GameWorld world(5, 5);
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});
    world.player().attackPower = 30;

    QVERIFY(world.tryPlayerAction(Direction::Right));

    QCOMPARE(world.enemies().size(), size_t(0));
    QCOMPARE(world.tokens(), 1);
    QVERIFY(!world.isOccupied({3, 2}));
}

void lifeStealHealsFromActualDamageAndClampsToMaxHp()
{
    GameWorld world(5, 5);
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});
    world.player().hp = 95;
    world.player().attackPower = 30;
    world.player().lifeStealPercent = 0.5;

    QVERIFY(world.tryPlayerAction(Direction::Right));

    QCOMPARE(world.player().hp, 100);
}
```

- [ ] **Step 2: Run tests to verify they fail**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: tests fail because moving into occupied enemy cells currently returns false.

- [ ] **Step 3: Implement CombatSystem and integrate it**

Create `src/model/CombatSystem.h`:

```cpp
#pragma once

#include "Unit.h"

struct AttackResult
{
    int damageDealt = 0;
    bool defenderDied = false;
};

class CombatSystem
{
public:
    static AttackResult attack(Unit &attacker, Unit &defender);
};
```

Create `src/model/CombatSystem.cpp`:

```cpp
#include "CombatSystem.h"

#include <algorithm>

AttackResult CombatSystem::attack(Unit &attacker, Unit &defender)
{
    const int previousHp = defender.hp;
    defender.hp = std::max(0, defender.hp - attacker.attackPower);
    const int damageDealt = previousHp - defender.hp;

    if (attacker.lifeStealPercent > 0.0 && damageDealt > 0) {
        const int healing = static_cast<int>(damageDealt * attacker.lifeStealPercent);
        attacker.hp = std::min(attacker.maxHp, attacker.hp + healing);
    }

    return {damageDealt, defender.hp == 0};
}
```

Modify `src/model/GameWorld.h` by adding private helpers:

```cpp
Unit *enemyById(int id);
void removeDeadEnemiesAndRewardTokens();
```

Modify `src/model/GameWorld.cpp`:

```cpp
#include "CombatSystem.h"
```

Replace the occupied-target branch inside `tryPlayerAction`:

```cpp
const std::optional<int> occupant = unitAt(target);
if (occupant.has_value()) {
    Unit *enemy = enemyById(*occupant);
    if (enemy == nullptr || m_player.attackCooldownRemainingMs > 0) {
        return false;
    }

    CombatSystem::attack(m_player, *enemy);
    m_player.attackCooldownRemainingMs = m_player.attackCooldownMs;
    removeDeadEnemiesAndRewardTokens();
    rebuildOccupancy();
    return true;
}

if (!m_map.isPassable(target)) {
    return false;
}
```

Add helper implementations:

```cpp
Unit *GameWorld::enemyById(int id)
{
    for (Unit &enemy : m_enemies) {
        if (enemy.id == id) {
            return &enemy;
        }
    }
    return nullptr;
}

void GameWorld::removeDeadEnemiesAndRewardTokens()
{
    const auto oldSize = m_enemies.size();
    m_enemies.erase(
        std::remove_if(m_enemies.begin(), m_enemies.end(), [](const Unit &enemy) {
            return enemy.hp <= 0;
        }),
        m_enemies.end());
    m_tokens += static_cast<int>(oldSize - m_enemies.size());
}
```

Add `src/model/CombatSystem.cpp` to `MAPWAR_MODEL_SOURCES`.

- [ ] **Step 4: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

Run:

```powershell
git add CMakeLists.txt src/model tests/model/tst_gameworld.cpp
git commit -m "feat: add player combat and rewards"
```

## Task 5: Add Enemy AI Movement And Adjacent Wind-Up Attacks

**Files:**
- Create: `src/model/EnemyAiSystem.h`
- Create: `src/model/EnemyAiSystem.cpp`
- Modify: `src/model/GameWorld.h`
- Modify: `src/model/GameWorld.cpp`
- Modify: `CMakeLists.txt`
- Modify: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Add failing enemy behavior tests**

Append these private slots:

```cpp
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

void enemySkipsMoveWhenChosenTargetIsOccupied()
{
    GameWorld world(8, 5);
    world.setPlayerPosition({1, 2});
    world.addEnemy({5, 2});
    world.addEnemy({4, 2});

    world.tick(500);

    QCOMPARE(world.enemies().front().position, Point({5, 2}));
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
    GameWorld world(6, 5);
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});

    world.tick(500);
    world.tick(250);

    QCOMPARE(world.player().hp, 97);
    QCOMPARE(world.enemies().front().attackCooldownRemainingMs, 900);
}
```

- [ ] **Step 2: Run tests to verify they fail**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: enemy tests fail because `tick` only reduces cooldowns.

- [ ] **Step 3: Implement EnemyAiSystem**

Create `src/model/EnemyAiSystem.h`:

```cpp
#pragma once

#include <functional>

#include "Direction.h"
#include "TileMap.h"
#include "Unit.h"

class EnemyAiSystem
{
public:
    using OccupiedPredicate = std::function<bool(Point)>;

    static bool isAdjacent(Point a, Point b);
    static Point chooseGreedyStep(const Unit &enemy,
                                  const Unit &player,
                                  const TileMap &map,
                                  const OccupiedPredicate &isOccupied);
};
```

Create `src/model/EnemyAiSystem.cpp`:

```cpp
#include "EnemyAiSystem.h"

#include <algorithm>
#include <array>
#include <cstdlib>

namespace {
int manhattan(Point a, Point b)
{
    return std::abs(a.x - b.x) + std::abs(a.y - b.y);
}
}

bool EnemyAiSystem::isAdjacent(Point a, Point b)
{
    return manhattan(a, b) == 1;
}

Point EnemyAiSystem::chooseGreedyStep(const Unit &enemy,
                                      const Unit &player,
                                      const TileMap &map,
                                      const OccupiedPredicate &isOccupied)
{
    std::array<Direction, 4> directions = {
        Direction::Up,
        Direction::Down,
        Direction::Left,
        Direction::Right,
    };

    std::stable_sort(directions.begin(), directions.end(), [&](Direction left, Direction right) {
        const Point leftTarget = enemy.position + offsetFor(left);
        const Point rightTarget = enemy.position + offsetFor(right);
        return manhattan(leftTarget, player.position) < manhattan(rightTarget, player.position);
    });

    const Point chosen = enemy.position + offsetFor(directions.front());
    if (!map.isPassable(chosen) || isOccupied(chosen)) {
        return enemy.position;
    }
    return chosen;
}
```

Modify `GameWorld::tick` so it reduces cooldowns, completes wind-ups, and attempts enemy moves:

```cpp
void GameWorld::tick(int deltaMs)
{
    reduceCooldowns(m_player, deltaMs);

    for (Unit &enemy : m_enemies) {
        reduceCooldowns(enemy, deltaMs);

        if (enemy.attackState == AttackState::WindingUp && enemy.attackWindupRemainingMs == 0) {
            if (EnemyAiSystem::isAdjacent(enemy.position, m_player.position)) {
                CombatSystem::attack(enemy, m_player);
            }
            enemy.attackState = AttackState::CoolingDown;
            enemy.attackCooldownRemainingMs = enemy.attackCooldownMs;
        }

        if (EnemyAiSystem::isAdjacent(enemy.position, m_player.position)) {
            if (enemy.attackState == AttackState::Ready && enemy.attackCooldownRemainingMs == 0) {
                enemy.attackState = AttackState::WindingUp;
                enemy.attackWindupRemainingMs = 250;
            }
            continue;
        }

        if (enemy.attackCooldownRemainingMs == 0 && enemy.attackState == AttackState::CoolingDown) {
            enemy.attackState = AttackState::Ready;
        }

        if (enemy.moveCooldownRemainingMs == 0) {
            m_occupancy.erase(enemy.position);
            const Point next = EnemyAiSystem::chooseGreedyStep(enemy, m_player, m_map, [&](Point point) {
                return isOccupied(point);
            });
            if (next != enemy.position) {
                enemy.position = next;
            }
            enemy.moveCooldownRemainingMs = enemy.moveCooldownMs;
            rebuildOccupancy();
        }
    }
}
```

Add this include to `GameWorld.cpp`:

```cpp
#include "EnemyAiSystem.h"
```

Add `src/model/EnemyAiSystem.cpp` to `MAPWAR_MODEL_SOURCES`.

- [ ] **Step 4: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

Run:

```powershell
git add CMakeLists.txt src/model tests/model/tst_gameworld.cpp
git commit -m "feat: add enemy movement and attacks"
```

## Task 6: Add GameController QML API And Snapshots

**Files:**
- Create: `src/controller/GameController.h`
- Create: `src/controller/GameController.cpp`
- Modify: `CMakeLists.txt`
- Modify: `src/main.cpp`
- Modify: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Add failing controller tests**

Append these private slots:

```cpp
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
```

Add include:

```cpp
#include "controller/GameController.h"
```

- [ ] **Step 2: Run tests to verify they fail**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: compilation fails because `GameController.h` does not exist.

- [ ] **Step 3: Implement GameController**

Create `src/controller/GameController.h`:

```cpp
#pragma once

#include <QObject>
#include <QVariantList>

#include "model/GameWorld.h"

class GameController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int playerHp READ playerHp NOTIFY stateChanged)
    Q_PROPERTY(int playerMaxHp READ playerMaxHp NOTIFY stateChanged)
    Q_PROPERTY(int playerTokens READ playerTokens NOTIFY stateChanged)
    Q_PROPERTY(int cameraX READ cameraX NOTIFY stateChanged)
    Q_PROPERTY(int cameraY READ cameraY NOTIFY stateChanged)

public:
    explicit GameController(QObject *parent = nullptr);

    int playerHp() const;
    int playerMaxHp() const;
    int playerTokens() const;
    int cameraX() const;
    int cameraY() const;

    Q_INVOKABLE void moveUp();
    Q_INVOKABLE void moveDown();
    Q_INVOKABLE void moveLeft();
    Q_INVOKABLE void moveRight();
    Q_INVOKABLE void update(int deltaMs);
    Q_INVOKABLE QVariantList visibleTiles(int columns, int rows) const;
    Q_INVOKABLE QVariantList visibleUnits() const;

signals:
    void stateChanged();

private:
    void act(Direction direction);
    void seedPrototypeWorld();

    GameWorld m_world;
};
```

Create `src/controller/GameController.cpp`:

```cpp
#include "GameController.h"

#include <QVariantMap>

GameController::GameController(QObject *parent)
    : QObject(parent)
    , m_world(300, 300)
{
    seedPrototypeWorld();
}

int GameController::playerHp() const
{
    return m_world.player().hp;
}

int GameController::playerMaxHp() const
{
    return m_world.player().maxHp;
}

int GameController::playerTokens() const
{
    return m_world.tokens();
}

int GameController::cameraX() const
{
    return m_world.player().position.x;
}

int GameController::cameraY() const
{
    return m_world.player().position.y;
}

void GameController::moveUp()
{
    act(Direction::Up);
}

void GameController::moveDown()
{
    act(Direction::Down);
}

void GameController::moveLeft()
{
    act(Direction::Left);
}

void GameController::moveRight()
{
    act(Direction::Right);
}

void GameController::update(int deltaMs)
{
    m_world.tick(deltaMs);
    emit stateChanged();
}

QVariantList GameController::visibleTiles(int columns, int rows) const
{
    QVariantList tiles;
    const int startX = cameraX() - columns / 2;
    const int startY = cameraY() - rows / 2;

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < columns; ++x) {
            const Point worldPoint{startX + x, startY + y};
            QVariantMap tile;
            tile["screenX"] = x;
            tile["screenY"] = y;
            tile["type"] = m_world.map().tileAt(worldPoint) == TileType::Floor ? "floor" : "stone";
            tiles.append(tile);
        }
    }
    return tiles;
}

QVariantList GameController::visibleUnits() const
{
    QVariantList units;
    const Point camera{cameraX(), cameraY()};

    QVariantMap player;
    player["type"] = "player";
    player["x"] = m_world.player().position.x - camera.x;
    player["y"] = m_world.player().position.y - camera.y;
    units.append(player);

    for (const Unit &enemy : m_world.enemies()) {
        QVariantMap item;
        item["type"] = "enemy";
        item["x"] = enemy.position.x - camera.x;
        item["y"] = enemy.position.y - camera.y;
        units.append(item);
    }
    return units;
}

void GameController::act(Direction direction)
{
    m_world.tryPlayerAction(direction);
    emit stateChanged();
}

void GameController::seedPrototypeWorld()
{
    for (int y = 0; y < m_world.map().height(); ++y) {
        for (int x = 0; x < m_world.map().width(); ++x) {
            if ((x * 31 + y * 17) % 100 < 15) {
                m_world.map().setTile({x, y}, TileType::Stone);
            }
        }
    }

    const Point spawn = m_world.player().position;
    for (int y = spawn.y - 3; y <= spawn.y + 3; ++y) {
        for (int x = spawn.x - 3; x <= spawn.x + 3; ++x) {
            m_world.map().setTile({x, y}, TileType::Floor);
        }
    }

    m_world.addEnemy({spawn.x + 8, spawn.y});
    m_world.addEnemy({spawn.x - 6, spawn.y + 4});
    m_world.addEnemy({spawn.x + 5, spawn.y - 5});
}
```

Modify `src/main.cpp`:

```cpp
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "controller/GameController.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    GameController controller;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("gameController", &controller);
    engine.loadFromModule("MapWar", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    return app.exec();
}
```

Modify `CMakeLists.txt` so controller sources are built into both the app and the test target:

```cmake
set(MAPWAR_CONTROLLER_SOURCES
    src/controller/GameController.cpp
)

qt_add_executable(MapWar
    src/main.cpp
    ${MAPWAR_MODEL_SOURCES}
    ${MAPWAR_CONTROLLER_SOURCES}
)

qt_add_executable(MapWarTests
    tests/model/tst_gameworld.cpp
    ${MAPWAR_MODEL_SOURCES}
    ${MAPWAR_CONTROLLER_SOURCES}
)
```

- [ ] **Step 4: Verify green**

Run:

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 5: Commit**

Run:

```powershell
git add CMakeLists.txt src/controller src/main.cpp tests/model/tst_gameworld.cpp
git commit -m "feat: expose game controller to qml"
```

## Task 7: Build QML View, Input, HUD, And Visible Grid Rendering

**Files:**
- Modify: `src/view/Main.qml`

- [ ] **Step 1: Replace starter UI with playable QML view**

Modify `src/view/Main.qml`:

```qml
import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root
    width: 960
    height: 640
    visible: true
    title: "MapWar"

    property int tileSize: 32
    property int columns: Math.ceil(width / tileSize) + 2
    property int rows: Math.ceil(height / tileSize) + 2
    property var tiles: []
    property var units: []

    function refresh() {
        tiles = gameController.visibleTiles(columns, rows)
        units = gameController.visibleUnits()
        mapCanvas.requestPaint()
    }

    Component.onCompleted: {
        refresh()
        forceActiveFocus()
    }

    Connections {
        target: gameController
        function onStateChanged() {
            refresh()
        }
    }

    Timer {
        interval: 33
        running: true
        repeat: true
        onTriggered: gameController.update(interval)
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Up || event.key === Qt.Key_W) {
            gameController.moveUp()
            event.accepted = true
        } else if (event.key === Qt.Key_Down || event.key === Qt.Key_S) {
            gameController.moveDown()
            event.accepted = true
        } else if (event.key === Qt.Key_Left || event.key === Qt.Key_A) {
            gameController.moveLeft()
            event.accepted = true
        } else if (event.key === Qt.Key_Right || event.key === Qt.Key_D) {
            gameController.moveRight()
            event.accepted = true
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#101512"

        Canvas {
            id: mapCanvas
            anchors.fill: parent

            onPaint: {
                const ctx = getContext("2d")
                ctx.reset()

                for (let i = 0; i < root.tiles.length; ++i) {
                    const tile = root.tiles[i]
                    ctx.fillStyle = tile.type === "floor" ? "#4f8f46" : "#686d70"
                    ctx.fillRect(tile.screenX * root.tileSize, tile.screenY * root.tileSize, root.tileSize, root.tileSize)
                    ctx.strokeStyle = "rgba(0, 0, 0, 0.12)"
                    ctx.strokeRect(tile.screenX * root.tileSize, tile.screenY * root.tileSize, root.tileSize, root.tileSize)
                }

                const centerX = Math.floor(root.columns / 2)
                const centerY = Math.floor(root.rows / 2)
                for (let j = 0; j < root.units.length; ++j) {
                    const unit = root.units[j]
                    const sx = (centerX + unit.x) * root.tileSize
                    const sy = (centerY + unit.y) * root.tileSize
                    ctx.fillStyle = unit.type === "player" ? "#2f80ed" : "#d64545"
                    ctx.fillRect(sx + 4, sy + 4, root.tileSize - 8, root.tileSize - 8)
                }
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.margins: 12
            width: 280
            height: 88
            color: "#19211d"
            border.color: "#33443b"
            radius: 6

            Column {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 6

                Text {
                    color: "white"
                    font.pixelSize: 18
                    text: "HP " + gameController.playerHp + " / " + gameController.playerMaxHp
                }

                Text {
                    color: "#d8e8d2"
                    font.pixelSize: 16
                    text: "Tokens " + gameController.playerTokens
                }

                Text {
                    color: "#9eb4a8"
                    font.pixelSize: 13
                    text: "Camera " + gameController.cameraX + ", " + gameController.cameraY
                }
            }
        }
    }
}
```

- [ ] **Step 2: Build app**

Run:

```powershell
cmake --build build
```

Expected: build succeeds.

- [ ] **Step 3: Run app manually**

Run:

```powershell
.\build\MapWar.exe
```

Expected: a Qt window opens with green and gray grid tiles, blue player square near center, red enemy squares, and a HUD.

- [ ] **Step 4: Manual smoke check**

Use arrow keys or WASD.

Expected:

- Player moves no faster than one cell per `400ms`.
- Pressing toward an adjacent enemy attacks rather than moves.
- Enemies approach over time.
- Camera values update as the player moves.
- HUD hp/tokens update after combat.

- [ ] **Step 5: Commit**

Run:

```powershell
git add src/view/Main.qml
git commit -m "feat: render playable qml grid prototype"
```

## Task 8: Final Verification And Cleanup

**Files:**
- Modify only if verification finds a concrete defect.

- [ ] **Step 1: Run full automated test suite**

Run:

```powershell
ctest --test-dir build --output-on-failure
```

Expected: all tests pass.

- [ ] **Step 2: Build release-style configuration if desired**

Run:

```powershell
cmake --build build --config Release
```

Expected: build succeeds, or if the generator is single-config, CMake reports the config argument is ignored and the build still succeeds.

- [ ] **Step 3: Review git status**

Run:

```powershell
git status --short
```

Expected: no uncommitted implementation changes.

- [ ] **Step 4: Record any manual verification notes**

If the QML app launches and the smoke check passed, add a short note to the final response:

```text
Manual check: launched MapWar, moved the player with arrow keys, confirmed camera/HUD updates and enemy approach.
```

If the app cannot launch because Qt runtime components are missing, report the exact missing dependency from the terminal output.

## Self-Review Notes

- Spec coverage: project skeleton, MVC boundaries, finite map, player movement/attack cooldowns, enemy local greedy movement, adjacent wind-up attacks, life steal, token rewards, visible grid rendering, and C++ model tests are all mapped to tasks.
- Deferred scope: upgrade UI, external art assets, polished hop animation, enemy scaling, and advanced skills remain intentionally outside phase one.
- Type consistency: plan uses `Point`, `Direction`, `TileMap`, `Unit`, `GameWorld`, `CombatSystem`, `EnemyAiSystem`, and `GameController` consistently across tasks.
