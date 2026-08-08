# MapWar Growth, Skills, Allies, And Boss Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the current uncapped growth and hard-coded skill behavior with a level-100 progression, unlockable/evolvable skills, player-faction damage score, poison-raised allies, fewer but stronger normal enemies, and 3x3 bosses at levels 50 and 100.

**Architecture:** Organize each MVC layer by responsibility before adding mechanics. Model is split into `core`, `combat`, `progression`, `ai`, and `world`; Controller separates commands/properties from snapshot mapping; View uses a small composition root plus focused scene/HUD/overlay components. Put tunable numbers in a pure C++ `BalanceConfig`, keep damage ownership and faction in the model, and keep QML limited to rendering and user gestures.

**Tech Stack:** C++17, Qt 6.11 Core/Quick/QML/Test, CMake, Ninja, Qt Test.

---

## Locked Numerical Decisions

These values fill gaps in the requested rules and are intentionally centralized so they can be changed without rewriting mechanics.

### Normal enemies

- Initial enemies: `12` instead of `28`.
- Spawn interval: `5000ms`.
- Target count: `min(120, 12 + 2 * floor(elapsedMs / 15000))`.
- Wave size: `min(6, 2 + floor(elapsedMs / 120000))`.
- Spawn distance: `16..22` cells.
- Difficulty step: every `20000ms` instead of `30000ms`.
- Base stats: `35 HP`, `6 attack`, `750ms move cooldown`, `900ms attack cooldown`, `8 XP`.
- Per difficulty step: `+10 HP`, `+2 attack`, `+3 XP`.
- Normal-enemy movement and attack cooldown do not accelerate with difficulty.

### Player

- Maximum level: `100`; experience gained at level 100 is ignored and displayed as `0 / 0`.
- Level-up: `+15 max HP`, no current-HP recovery, `+1 attack`.
- Attack cooldown interpolates from `350ms` at level 1 to `170ms` at level 100.
- Move cooldown interpolates from `220ms` at level 1 to `120ms` at level 100.
- Score is `std::int64_t` inside the Qt-free model and `qint64` at the controller/QML boundary. It counts actual post-clamp damage dealt by the player faction: player attacks, poison, reflection, and reanimated-allied attacks.

### Base skills

- The player starts with all five skills locked.
- At every ordinary five-level milestone, shuffle the eligible base pool, show three distinct cards, and choose one.
- Lifesteal unlocks at `5%`; every lifesteal card adds `5%`; no percentage cap. It heals from actual player normal/dash/explosion damage with fractional healing floored; poison, reflection, and ally attacks do not leech.
- Retribution unlocks with `5000ms` recharge, one fully blocked hit, `100%` reflection, and `1000ms` invulnerability after the block. Power cards add `50%`; cooldown cards subtract `1000ms`, minimum `2000ms`.
- Poison unlocks at `50 DPS`; power cards add `25 DPS`; duration is `3000ms`; no DPS cap. Player normal/dash/explosion hits apply it; repeated hits refresh one non-stacking effect at the current DPS.
- Explosion unlocks at `5000ms`, Manhattan range `1`, and `2.0x` attack damage. Range cards add `1`, maximum range `5`; cooldown cards subtract `1000ms`, minimum `2000ms`.
- Dash unlocks at `2000ms`, distance `5`, and `2.0x` attack damage. Cooldown cards subtract `500ms`, minimum `500ms`.
- Attack multipliers are rounded to the nearest integer; score and leech always use actual post-clamp HP loss.

### Evolution milestones

- Levels `10`, `30`, and `60` show evolution cards only.
- Level 10 shows all three unchosen evolutions.
- Level 30 shows the two remaining evolutions.
- Level 60 shows the single remaining evolution.
- Evolution can unlock its base skill if that skill is still locked.
- `Piercing Lance`: dash name changes, minimum travel becomes 10 cells, damage becomes `5.0x`, it damages and passes through enemies, and if cell 10 contains an enemy it continues through the contiguous enemy landing chain until the first empty cell.
- `Art Is Explosion`: explosion damage becomes `5.0x`; five distinct centers are used (center/up/down/left/right); one enemy can take damage at most once per cast.
- `Reanimation`: a normal enemy killed by poison returns at full inherited max HP as an ally; allies inherit attack/move/attack-cooldown stats, target the nearest hostile, add their actual damage to score, and grant no XP for their attacks.

### Bosses

- Spawn once when the player reaches levels `50` and `100`.
- Both use the same behavior and stats except max HP: `1000` and `3000`.
- Footprint: `3x3`; move cooldown `1200ms`; collision attack `100` damage every `2500ms` with `500ms` wind-up.
- Cross attack every `6000ms` with `750ms` telegraph; arm length `6`, arm thickness `3`, direct damage `150`, then `50 DPS` poison for `3000ms`.
- Boss movement converts stone cells under its next footprint to floor.
- Bosses grant no experience because their spawn is level-gated; damage to bosses still increases score.

## File Structure

- `src/model/core/Point.h`, `Direction.h`, `TileMap.*`, `Unit.*`: dependency-light domain data, geometry, tiles, identity, faction, footprint, and timers.
- `src/model/combat/CombatSystem.*`: attempted/actual damage, immunity, guard, reflection, poison application, and damage results.
- `src/model/progression/BalanceConfig.h`, `SkillSystem.*`: all numbers, growth curves, card eligibility, unlocks, and evolutions.
- `src/model/ai/EnemyAiSystem.*`, `AllyAiSystem.*`, `BossSystem.*`: one focused decision system per actor family.
- `src/model/world/GameWorld.*`: owns entities, time, occupancy, score, spawn milestones, and delegates rules to focused systems.
- `src/controller/GameController.*`: QML commands, lifecycle, Qt properties, and model ownership only.
- `src/controller/SnapshotMapper.*`: converts model state/events to `QVariantMap`/`QVariantList`; contains no gameplay mutation.
- `src/view/Main.qml`: composition root, keyboard shortcuts, update timer, and component wiring.
- `src/view/GameScene.qml`: camera, canvas drawing, interpolation, combat effects, boss cross warnings, and unit rendering.
- `src/view/components/HudPanel.qml`: player HP/EXP/score and skill values.
- `src/view/components/SkillCardOverlay.qml`: normal/evolution choices.
- `src/view/components/BossHealthBar.qml`: active boss name and HP.
- `src/view/components/PauseOverlay.qml`, `GameOverOverlay.qml`: modal presentation only.
- `tests/model/tst_gameworld.cpp`, `tst_progression.cpp`, `tst_skills.cpp`, `tst_boss.cpp`: model behavior by responsibility.
- `tests/controller/tst_gamecontroller.cpp`: controller properties and snapshot contracts.
- `docs/game-balance.md`: Chinese player-facing balance reference; mirrors `BalanceConfig` and the tested gameplay rules.
- `CMakeLists.txt`: grouped model sources, QML component files, and one Qt Test executable per test file.

## Task 0: Reorganize The Existing MVC Layers

**Files:**
- Move: existing `src/model/*` into responsibility subdirectories listed above
- Create: `src/controller/SnapshotMapper.h`
- Create: `src/controller/SnapshotMapper.cpp`
- Create: `src/view/GameScene.qml`
- Create: `src/view/components/HudPanel.qml`
- Create: `src/view/components/SkillCardOverlay.qml`
- Create: `src/view/components/BossHealthBar.qml`
- Create: `src/view/components/PauseOverlay.qml`
- Create: `src/view/components/GameOverOverlay.qml`
- Create: `tests/controller/tst_gamecontroller.cpp`
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Modify: `src/view/Main.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Move model files without changing behavior**

```powershell
New-Item -ItemType Directory -Force src/model/core,src/model/combat,src/model/progression,src/model/ai,src/model/world | Out-Null
git mv src/model/Point.h src/model/Direction.h src/model/TileMap.h src/model/TileMap.cpp src/model/Unit.h src/model/Unit.cpp src/model/core/
git mv src/model/CombatSystem.h src/model/CombatSystem.cpp src/model/combat/
git mv src/model/EnemyAiSystem.h src/model/EnemyAiSystem.cpp src/model/ai/
git mv src/model/GameWorld.h src/model/GameWorld.cpp src/model/world/
```

Update includes to use paths such as `model/core/Unit.h`, `model/combat/CombatSystem.h`, and `model/world/GameWorld.h`. Keep `src` as the include root.

- [ ] **Step 2: Define grouped CMake sources and reusable test targets**

```cmake
set(MAPWAR_MODEL_SOURCES
    src/model/core/TileMap.cpp
    src/model/core/Unit.cpp
    src/model/combat/CombatSystem.cpp
    src/model/ai/EnemyAiSystem.cpp
    src/model/world/GameWorld.cpp
)

set(MAPWAR_CONTROLLER_SOURCES
    src/controller/GameController.cpp
    src/controller/SnapshotMapper.cpp
)

function(add_mapwar_test target source)
    qt_add_executable(${target} MANUAL_FINALIZATION
        ${source}
        ${MAPWAR_MODEL_SOURCES}
        ${ARGN}
    )
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE FALSE)
    target_link_libraries(${target} PRIVATE Qt6::Core Qt6::Test)
    target_include_directories(${target} PRIVATE src)
    qt_finalize_target(${target})
    add_test(NAME ${target} COMMAND ${target})
    if(WIN32)
        set_tests_properties(${target} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QT_BIN_DIR}"
        )
    endif()
endfunction()

add_mapwar_test(MapWarWorldTests tests/model/tst_gameworld.cpp)
add_mapwar_test(MapWarControllerTests tests/controller/tst_gamecontroller.cpp
    ${MAPWAR_CONTROLLER_SOURCES})
```

Move the existing `QT_BIN_DIR` discovery block above the test registrations so every focused test can locate the release Qt DLLs on Windows. Model test targets deliberately omit controller sources, enforcing the Model → no Qt UI dependency boundary.

- [ ] **Step 3: Extract snapshot conversion from the controller**

Create `SnapshotMapper.h`:

```cpp
#pragma once

#include <QVariantList>
#include <QVariantMap>

class GameWorld;

class SnapshotMapper
{
public:
    static QVariantList visibleTiles(const GameWorld &world, int cameraX, int cameraY,
                                     int columns, int rows);
    static QVariantList visibleUnits(const GameWorld &world, int cameraX, int cameraY);
    static QVariantMap combatEvent(const GameWorld &world);
    static QVariantMap dashEvent(const GameWorld &world);
    static QVariantMap deathEvent(const GameWorld &world);
    static QVariantMap skillStatus(const GameWorld &world);
    static QVariantList skillCards(const GameWorld &world);
    static QVariantMap activeBoss(const GameWorld &world);
    static QVariantList crossTelegraphs(const GameWorld &world);
};
```

Move the existing QVariant-building bodies unchanged into `SnapshotMapper.cpp`. `GameController` methods become one-line delegations and retain the same public QML API, so this commit changes structure without changing behavior.

Create the first controller contract test before moving the bodies:

```cpp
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
```

- [ ] **Step 4: Split the QML view by stable interfaces**

`Main.qml` keeps `ApplicationWindow`, the 33ms timer, shortcuts, pause state, and calls into `GameScene`, `HudPanel`, and overlays. `GameScene.qml` exposes:

```qml
Item {
    id: scene
    required property var gameController
    property var skillStatus: ({})
    signal facingChanged(string direction)
    function refresh() { /* existing tile/unit/event refresh bodies */ }
    function moveDirection(direction) { /* existing movement dispatch body */ }
    function triggerDash() { /* existing dash dispatch body */ }
    function triggerExplosion() { /* existing explosion dispatch body */ }
}
```

`HudPanel.qml` exposes `gameController`, `skillStatus`, and `facingDirection`. `SkillCardOverlay.qml` exposes `cards` and emits `cardChosen(int optionId)`. `BossHealthBar.qml` exposes `boss`. Pause/GameOver overlays expose only `visible` and presentation signals. Move the existing drawing/functions unchanged before adding new mechanics.

Register every component in the same QML module and preserve the direct startup resource layout:

```cmake
set_source_files_properties(src/view/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
set_source_files_properties(src/view/GameScene.qml PROPERTIES QT_RESOURCE_ALIAS GameScene.qml)
set_source_files_properties(src/view/components/HudPanel.qml
    PROPERTIES QT_RESOURCE_ALIAS components/HudPanel.qml)
set_source_files_properties(src/view/components/SkillCardOverlay.qml
    PROPERTIES QT_RESOURCE_ALIAS components/SkillCardOverlay.qml)
set_source_files_properties(src/view/components/BossHealthBar.qml
    PROPERTIES QT_RESOURCE_ALIAS components/BossHealthBar.qml)
set_source_files_properties(src/view/components/PauseOverlay.qml
    PROPERTIES QT_RESOURCE_ALIAS components/PauseOverlay.qml)
set_source_files_properties(src/view/components/GameOverOverlay.qml
    PROPERTIES QT_RESOURCE_ALIAS components/GameOverOverlay.qml)

qt_add_qml_module(MapWar
    URI MapWar
    VERSION 1.0
    QML_FILES
        src/view/Main.qml
        src/view/GameScene.qml
        src/view/components/HudPanel.qml
        src/view/components/SkillCardOverlay.qml
        src/view/components/BossHealthBar.qml
        src/view/components/PauseOverlay.qml
        src/view/components/GameOverOverlay.qml
)
```

`Main.qml` imports the local component directory with `import "components"`; `GameScene` remains at the module root. Keep `main.cpp` loading `qrc:/MapWar/Main.qml`, which is the already verified non-debug startup path.

- [ ] **Step 5: Verify architecture-only behavior**

```powershell
cmake -S . -B build-balance -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.11.0/msvc2022_64 -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe
cmake --build build-balance --target MapWar MapWarWorldTests MapWarControllerTests
ctest --test-dir build-balance --output-on-failure
```

Expected: the application behaves like the current no-image version and all pre-existing tests pass.

- [ ] **Step 6: Commit**

```powershell
git add CMakeLists.txt src/model src/controller src/view tests/controller
git commit -m "refactor: organize MVC modules by responsibility"
```

## Task 1: Centralize Balance And Unit Identity

**Files:**
- Create: `src/model/progression/BalanceConfig.h`
- Modify: `src/model/core/Unit.h`
- Modify: `src/model/core/Unit.cpp`
- Modify: `CMakeLists.txt`
- Create: `tests/model/tst_progression.cpp`

- [ ] **Step 1: Write failing base-stat and curve tests**

```cpp
void newBalanceStartsWithStrongerSlowerEnemy()
{
    const Unit enemy = Unit::createEnemy(2, {4, 4});
    QCOMPARE(enemy.maxHp, 35);
    QCOMPARE(enemy.attackPower, 6);
    QCOMPARE(enemy.moveCooldownMs, 750);
    QCOMPARE(enemy.attackCooldownMs, 900);
    QCOMPARE(enemy.experienceReward, 8);
}

void playerCooldownsReachTheirFloorsAtLevelOneHundred()
{
    QCOMPARE(BalanceConfig::playerAttackCooldownMs(1), 350);
    QCOMPARE(BalanceConfig::playerAttackCooldownMs(50), 261);
    QCOMPARE(BalanceConfig::playerAttackCooldownMs(100), 170);
    QCOMPARE(BalanceConfig::playerMoveCooldownMs(1), 220);
    QCOMPARE(BalanceConfig::playerMoveCooldownMs(100), 120);
}
```

- [ ] **Step 2: Add the complete balance header**

```cpp
#pragma once

#include <algorithm>
#include <cmath>

namespace BalanceConfig {
constexpr int maxPlayerLevel = 100;
constexpr int playerInitialHp = 100;
constexpr int playerHpPerLevel = 15;
constexpr int playerInitialAttack = 10;
constexpr int playerAttackPerLevel = 1;
constexpr int playerInitialAttackCooldownMs = 350;
constexpr int playerMinimumAttackCooldownMs = 170;
constexpr int playerInitialMoveCooldownMs = 220;
constexpr int playerMinimumMoveCooldownMs = 120;

constexpr int enemyInitialHp = 35;
constexpr int enemyInitialAttack = 6;
constexpr int enemyMoveCooldownMs = 750;
constexpr int enemyAttackCooldownMs = 900;
constexpr int enemyInitialExperience = 8;
constexpr int enemyDifficultyStepMs = 20000;
constexpr int enemyHpPerDifficulty = 10;
constexpr int enemyAttackPerDifficulty = 2;
constexpr int enemyExperiencePerDifficulty = 3;
constexpr int initialEnemyCount = 12;
constexpr int spawnIntervalMs = 5000;
constexpr int maximumEnemyCount = 120;
constexpr int spawnMinDistance = 16;
constexpr int spawnMaxDistance = 22;

constexpr int lifestealStepPercent = 5;
constexpr int retributionInitialCooldownMs = 5000;
constexpr int retributionMinimumCooldownMs = 2000;
constexpr int retributionCooldownStepMs = 1000;
constexpr int retributionInitialPercent = 100;
constexpr int retributionPercentStep = 50;
constexpr int retributionInvulnerabilityMs = 1000;
constexpr int poisonInitialDps = 50;
constexpr int poisonDpsStep = 25;
constexpr int poisonDurationMs = 3000;
constexpr int explosionInitialCooldownMs = 5000;
constexpr int explosionMinimumCooldownMs = 2000;
constexpr int explosionCooldownStepMs = 1000;
constexpr int explosionInitialRange = 1;
constexpr int explosionMaximumRange = 5;
constexpr double explosionMultiplier = 2.0;
constexpr double evolvedExplosionMultiplier = 5.0;
constexpr int dashInitialCooldownMs = 2000;
constexpr int dashMinimumCooldownMs = 500;
constexpr int dashCooldownStepMs = 500;
constexpr int dashDistance = 5;
constexpr int piercingLanceDistance = 10;
constexpr double dashMultiplier = 2.0;
constexpr double piercingLanceMultiplier = 5.0;

constexpr int bossSize = 3;
constexpr int bossMoveCooldownMs = 1200;
constexpr int bossAttackPower = 100;
constexpr int bossContactCooldownMs = 2500;
constexpr int bossContactWindupMs = 500;
constexpr int bossCrossCooldownMs = 6000;
constexpr int bossCrossWindupMs = 750;
constexpr int bossCrossArmLength = 6;
constexpr int bossCrossThickness = 3;
constexpr int bossCrossDamage = 150;

inline int interpolateCooldown(int level, int initialValue, int minimumValue)
{
    const int clampedLevel = std::clamp(level, 1, maxPlayerLevel);
    const double progress = static_cast<double>(clampedLevel - 1) / (maxPlayerLevel - 1);
    return static_cast<int>(std::lround(initialValue + (minimumValue - initialValue) * progress));
}

inline int playerAttackCooldownMs(int level)
{
    return interpolateCooldown(level, playerInitialAttackCooldownMs, playerMinimumAttackCooldownMs);
}

inline int playerMoveCooldownMs(int level)
{
    return interpolateCooldown(level, playerInitialMoveCooldownMs, playerMinimumMoveCooldownMs);
}

inline int targetEnemyCount(int elapsedMs)
{
    return std::min(maximumEnemyCount, initialEnemyCount + 2 * (elapsedMs / 15000));
}

inline int spawnWaveSize(int elapsedMs)
{
    return std::min(6, 2 + elapsedMs / 120000);
}
}
```

- [ ] **Step 3: Add faction and unit-kind data**

```cpp
enum class Faction { Player, Hostile };
enum class UnitKind { Player, NormalEnemy, Ally, Boss };

struct Unit
{
    int id = 0;
    UnitKind kind = UnitKind::NormalEnemy;
    Faction faction = Faction::Hostile;
    int ownerId = 0;
    int footprintSize = 1;
    Point position;
    int hp = 1;
    int maxHp = 1;
    int level = 1;
    int experienceReward = 0;
    int attackPower = 1;
    int attackCooldownMs = 1000;
    int moveCooldownMs = 1000;
    int attackCooldownRemainingMs = 0;
    int moveCooldownRemainingMs = 0;
    int attackWindupRemainingMs = 0;
    int poisonDps = 0;
    int poisonRemainingMs = 0;
    int poisonOwnerId = 0;
    int invulnerabilityRemainingMs = 0;
    AttackState attackState = AttackState::Ready;

    static Unit createPlayer(int id, Point position);
    static Unit createEnemy(int id, Point position);
    static Unit createBoss(int id, Point position, int maxHp);
};
```

Use `BalanceConfig` in all three factories. A boss has hostile faction, `footprintSize = 3`, zero XP, and the locked boss attack/movement values.

Register the focused test target in `CMakeLists.txt`:

```cmake
add_mapwar_test(MapWarProgressionTests tests/model/tst_progression.cpp)
```

- [ ] **Step 4: Build and run the focused tests**

```powershell
cmake --build build-balance --target MapWarProgressionTests
ctest --test-dir build-balance --output-on-failure
```

Expected: all base-stat and curve tests pass.

- [ ] **Step 5: Commit**

```powershell
git add CMakeLists.txt src/model/progression/BalanceConfig.h src/model/core/Unit.h src/model/core/Unit.cpp tests/model/tst_progression.cpp
git commit -m "refactor: centralize growth and unit balance"
```

## Task 2: Cap Progression And Track Player-Faction Damage Score

**Files:**
- Modify: `src/model/combat/CombatSystem.h`
- Modify: `src/model/combat/CombatSystem.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Test: `tests/model/tst_progression.cpp`

- [ ] **Step 1: Write failing progression and score tests**

```cpp
void playerStopsAtLevelOneHundredWithoutHealingOnLevelUp()
{
    GameWorld world(20, 20);
    world.player().hp = 40;
    world.addExperienceForTesting(1000000);
    while (world.isUpgradeChoicePending()) {
        QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        world.addExperienceForTesting(1000000);
    }
    QCOMPARE(world.playerLevel(), 100);
    QCOMPARE(world.player().hp, 40);
    QCOMPARE(world.player().attackPower, 109);
    QCOMPARE(world.player().attackCooldownMs, 170);
    QCOMPARE(world.player().moveCooldownMs, 120);
    QCOMPARE(world.playerExperience(), 0);
    QCOMPARE(world.playerExperienceToNextLevel(), 0);
}

void scoreUsesActualPlayerFactionDamageWithoutOverkill()
{
    GameWorld world(8, 8);
    world.setPlayerPosition({2, 2});
    world.player().attackPower = 50;
    world.addEnemy({3, 2});
    QVERIFY(world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.score(), std::int64_t(35));
}
```

- [ ] **Step 2: Extend attack results and centralize owned damage**

```cpp
struct AttackResult
{
    int attemptedDamage = 0;
    int damageDealt = 0;
    int reflectedDamage = 0;
    bool blocked = false;
    bool targetKilled = false;
};
```

Add `#include <cstdint>`, `std::int64_t m_score = 0`, `std::int64_t score() const`, and:

```cpp
void GameWorld::addScoreForPlayerFactionDamage(Faction sourceFaction, int actualDamage)
{
    if (sourceFaction == Faction::Player && actualDamage > 0) {
        m_score += actualDamage;
    }
}
```

All normal attacks, dash, explosion, poison, and retribution pass an explicit source faction to this method. Player and reanimated-allied attacks use `Faction::Player`; hostile attacks use `Faction::Hostile`. `Unit::ownerId` still describes summon/effect ownership for poison kills and targeting, while faction controls score attribution.

- [ ] **Step 3: Replace level-up mutation with exact level formulas**

```cpp
void GameWorld::applyLevelUp()
{
    if (m_playerLevel >= BalanceConfig::maxPlayerLevel) {
        m_playerExperience = 0;
        m_playerExperienceToNextLevel = 0;
        return;
    }
    ++m_playerLevel;
    m_player.level = m_playerLevel;
    m_playerExperienceToNextLevel = m_playerLevel == BalanceConfig::maxPlayerLevel
        ? 0
        : experienceRequiredForLevel(m_playerLevel);
    m_player.maxHp += BalanceConfig::playerHpPerLevel;
    m_player.attackPower += BalanceConfig::playerAttackPerLevel;
    m_player.attackCooldownMs = BalanceConfig::playerAttackCooldownMs(m_playerLevel);
    m_player.moveCooldownMs = BalanceConfig::playerMoveCooldownMs(m_playerLevel);
    if (m_playerLevel % 5 == 0) {
        createSkillUpgradeChoices();
    }
    spawnBossForReachedLevel();
}
```

Do not modify `m_player.hp` during level-up. `awardExperience()` returns immediately at level 100.

- [ ] **Step 4: Expose the score**

Add `Q_PROPERTY(qint64 score READ score NOTIFY stateChanged)` and return `m_world.score()` from `GameController`.

- [ ] **Step 5: Verify and commit**

```powershell
cmake --build build-balance --target MapWarProgressionTests
ctest --test-dir build-balance --output-on-failure
git add src/model/combat/CombatSystem.h src/model/combat/CombatSystem.cpp src/model/world/GameWorld.h src/model/world/GameWorld.cpp src/controller/GameController.h src/controller/GameController.cpp tests/model/tst_progression.cpp
git commit -m "feat: cap player growth and track damage score"
```

## Task 3: Replace The Skill Deck With Unlock And Upgrade Cards

**Files:**
- Create: `src/model/progression/SkillSystem.h`
- Create: `src/model/progression/SkillSystem.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Modify: `CMakeLists.txt`
- Create: `tests/model/tst_skills.cpp`

- [ ] **Step 1: Write failing deck tests**

```cpp
void playerStartsWithEverySkillLocked()
{
    GameWorld world(10, 10);
    QVERIFY(!world.skills().lifestealUnlocked);
    QVERIFY(!world.skills().retributionUnlocked);
    QVERIFY(!world.skills().poisonUnlocked);
    QVERIFY(!world.skills().explosionUnlocked);
    QVERIFY(!world.skills().dashUnlocked);
    QVERIFY(!world.tryPlayerDash(Direction::Right));
    QVERIFY(!world.tryPlayerExplosion());
}

void ordinaryMilestoneDrawsThreeEligibleBaseCards()
{
    GameWorld world(10, 10, 7u);
    world.addExperienceForTesting(128);
    QCOMPARE(world.playerLevel(), 5);
    QCOMPARE(world.pendingSkillOptions().size(), size_t(3));
    QVERIFY(std::all_of(world.pendingSkillOptions().begin(), world.pendingSkillOptions().end(),
        [](const SkillCard &card) { return !card.isEvolution; }));
}

void evolutionMilestonesExcludeBaseStatCards()
{
    GameWorld world(10, 10, 9u);
    world.addExperienceForTesting(128);
    QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
    world.addExperienceForTesting(340);
    QCOMPARE(world.playerLevel(), 10);
    QCOMPARE(world.pendingSkillOptions().size(), size_t(3));
    QVERIFY(std::all_of(world.pendingSkillOptions().begin(), world.pendingSkillOptions().end(),
        [](const SkillCard &card) { return card.isEvolution; }));
}
```

- [ ] **Step 2: Define complete skill and card state**

```cpp
enum class SkillId { Lifesteal, Retribution, Poison, Explosion, Dash };
enum class EvolutionId { PiercingLance, ArtIsExplosion, Reanimation };
enum class CardEffect {
    UnlockLifesteal, IncreaseLifesteal,
    UnlockRetribution, IncreaseRetribution, ReduceRetributionCooldown,
    UnlockPoison, IncreasePoison,
    UnlockExplosion, IncreaseExplosionRange, ReduceExplosionCooldown,
    UnlockDash, ReduceDashCooldown,
    EvolvePiercingLance, EvolveArtIsExplosion, EvolveReanimation
};

struct SkillCard
{
    int id = 0;
    CardEffect effect = CardEffect::UnlockLifesteal;
    bool isEvolution = false;
};

struct PlayerSkillState
{
    bool lifestealUnlocked = false;
    int lifestealPercent = 0;
    bool retributionUnlocked = false;
    int retributionPercent = 0;
    int retributionCooldownMs = BalanceConfig::retributionInitialCooldownMs;
    int retributionCooldownRemainingMs = 0;
    bool retributionReady = false;
    bool poisonUnlocked = false;
    int poisonDps = 0;
    bool explosionUnlocked = false;
    int explosionCooldownMs = BalanceConfig::explosionInitialCooldownMs;
    int explosionRange = BalanceConfig::explosionInitialRange;
    bool dashUnlocked = false;
    int dashCooldownMs = BalanceConfig::dashInitialCooldownMs;
    bool piercingLance = false;
    bool artIsExplosion = false;
    bool reanimation = false;
};
```

Make card draws deterministic without introducing Qt into the model:

```cpp
#include <cstdint>
#include <random>

explicit GameWorld(int width, int height,
                   std::uint32_t randomSeed = std::random_device{}());

std::mt19937 m_rng;
```

Initialize `m_rng(randomSeed)` in the constructor and remove the function-static generator from `createSkillUpgradeChoices()`. Production keeps a random default; tests pass fixed seeds.

- [ ] **Step 3: Generate eligible cards**

`SkillSystem::basePool()` adds one unlock card for each locked skill. For an unlocked skill it adds its numerical cards, omitting cooldown/range cards already at their explicit minima/maxima. Shuffle ordinary milestones with the `std::mt19937` owned by `GameWorld` and return `min(3, pool.size())` distinct cards. `SkillSystem::evolutionPool()` returns all unchosen evolution cards without sampling, producing exactly 3, 2, and 1 candidates at levels 10, 30, and 60.

- [ ] **Step 4: Apply exact card effects**

```cpp
case CardEffect::UnlockLifesteal:
    skills.lifestealUnlocked = true;
    skills.lifestealPercent = BalanceConfig::lifestealStepPercent;
    break;
case CardEffect::IncreaseLifesteal:
    skills.lifestealPercent += BalanceConfig::lifestealStepPercent;
    break;
case CardEffect::UnlockRetribution:
    skills.retributionUnlocked = true;
    skills.retributionPercent = BalanceConfig::retributionInitialPercent;
    skills.retributionReady = true;
    break;
case CardEffect::IncreaseRetribution:
    skills.retributionPercent += BalanceConfig::retributionPercentStep;
    break;
case CardEffect::ReduceRetributionCooldown:
    skills.retributionCooldownMs = std::max(BalanceConfig::retributionMinimumCooldownMs,
        skills.retributionCooldownMs - BalanceConfig::retributionCooldownStepMs);
    break;
case CardEffect::UnlockPoison:
    skills.poisonUnlocked = true;
    skills.poisonDps = BalanceConfig::poisonInitialDps;
    break;
case CardEffect::IncreasePoison:
    skills.poisonDps += BalanceConfig::poisonDpsStep;
    break;
case CardEffect::UnlockExplosion:
    skills.explosionUnlocked = true;
    break;
case CardEffect::IncreaseExplosionRange:
    skills.explosionRange = std::min(BalanceConfig::explosionMaximumRange, skills.explosionRange + 1);
    break;
case CardEffect::ReduceExplosionCooldown:
    skills.explosionCooldownMs = std::max(BalanceConfig::explosionMinimumCooldownMs,
        skills.explosionCooldownMs - BalanceConfig::explosionCooldownStepMs);
    break;
case CardEffect::UnlockDash:
    skills.dashUnlocked = true;
    break;
case CardEffect::ReduceDashCooldown:
    skills.dashCooldownMs = std::max(BalanceConfig::dashMinimumCooldownMs,
        skills.dashCooldownMs - BalanceConfig::dashCooldownStepMs);
    break;
```

Register the focused test target in `CMakeLists.txt`:

```cmake
add_mapwar_test(MapWarSkillTests tests/model/tst_skills.cpp)
```

- [ ] **Step 5: Verify and commit**

```powershell
cmake --build build-balance --target MapWarSkillTests
ctest --test-dir build-balance --output-on-failure
git add CMakeLists.txt src/model/progression/SkillSystem.h src/model/progression/SkillSystem.cpp src/model/world/GameWorld.h src/model/world/GameWorld.cpp tests/model/tst_skills.cpp
git commit -m "feat: add unlockable skill card progression"
```

## Task 4: Implement Base Skill Mechanics Correctly

**Files:**
- Modify: `src/model/combat/CombatSystem.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Test: `tests/model/tst_skills.cpp`

- [ ] **Step 1: Add failing tests for all five skills**

```cpp
void lifestealUnlockHealsFivePercentOfActualDamage()
{
    GameWorld world(10, 10);
    world.unlockSkillForTesting(CardEffect::UnlockLifesteal);
    world.player().hp = 50;
    world.player().attackPower = 20;
    world.setPlayerPosition({2, 2});
    world.addEnemy({3, 2});
    QVERIFY(world.tryPlayerAction(Direction::Right));
    QCOMPARE(world.player().hp, 51);
}

void retributionBlocksOnceReflectsAndRecharges()
{
    GameWorld world(10, 10);
    world.unlockSkillForTesting(CardEffect::UnlockRetribution);
    const int enemyId = world.addEnemy({3, 2});
    world.enemyByIdForTesting(enemyId).attackPower = 10;

    world.damagePlayerForTesting(enemyId, 10);
    QCOMPARE(world.player().hp, world.player().maxHp);
    QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 25);
    QVERIFY(!world.skills().retributionReady);

    world.damagePlayerForTesting(enemyId, 10); // covered by the 1000ms immunity
    QCOMPARE(world.player().hp, world.player().maxHp);
    world.tick(1000);
    world.damagePlayerForTesting(enemyId, 10); // guard is still recharging
    QCOMPARE(world.player().hp, world.player().maxHp - 10);
    world.tick(4000);
    QVERIFY(world.skills().retributionReady);
}

void poisonUsesExactThreeSecondAccumulatedDamage()
{
    GameWorld world(10, 10);
    const int enemyId = world.addEnemy({4, 4});
    Unit &enemy = world.enemyByIdForTesting(enemyId);
    enemy.maxHp = enemy.hp = 500;
    world.applyPoisonForTesting(enemyId, world.player().id, 50, 3000);
    world.tick(333);
    world.tick(667);
    world.tick(1500);
    world.tick(500);
    QCOMPARE(world.enemyByIdForTesting(enemyId).hp, 350);
    QCOMPARE(world.score(), std::int64_t(150));
}

void ordinaryExplosionDoesNotMultiplyDuplicateCenters()
{
    GameWorld world(20, 20);
    world.setPlayerPosition({10, 10});
    world.unlockSkillForTesting(CardEffect::UnlockExplosion);
    world.player().attackPower = 10;
    world.addEnemy({11, 10});
    QVERIFY(world.tryPlayerExplosion());
    QCOMPARE(world.enemies().front().hp, 15);
    QCOMPARE(world.score(), std::int64_t(20));
}

void dashTravelsFiveCellsAndDealsTwiceAttack()
{
    GameWorld emptyWorld(20, 5);
    emptyWorld.setPlayerPosition({2, 2});
    emptyWorld.unlockSkillForTesting(CardEffect::UnlockDash);
    QVERIFY(emptyWorld.tryPlayerDash(Direction::Right));
    QCOMPARE(emptyWorld.player().position, Point({7, 2}));

    GameWorld hitWorld(20, 5);
    hitWorld.setPlayerPosition({2, 2});
    hitWorld.unlockSkillForTesting(CardEffect::UnlockDash);
    hitWorld.player().attackPower = 10;
    hitWorld.addEnemy({5, 2});
    QVERIFY(hitWorld.tryPlayerDash(Direction::Right));
    QCOMPARE(hitWorld.enemies().front().hp, 15);
    QCOMPARE(hitWorld.score(), std::int64_t(20));
}
```

Expose `damagePlayerForTesting()` and `applyPoisonForTesting()` only under the same test-helper section as the existing `addExperienceForTesting()` methods; both must call the production damage/poison paths rather than duplicating combat rules.

- [ ] **Step 2: Use accumulated poison damage instead of per-tick minimums**

Add `int poisonDamageRemainder = 0` to `Unit`. For each poison update:

```cpp
const int scaledDamage = enemy.poisonDps * activeDeltaMs + enemy.poisonDamageRemainder;
const int damage = scaledDamage / 1000;
enemy.poisonDamageRemainder = scaledDamage % 1000;
```

Only apply positive damage, clamp active time to remaining duration, and record actual player-faction damage in score.

- [ ] **Step 3: Implement rechargeable retribution**

When an incoming hostile hit reaches the player: ignore it during invulnerability; otherwise, if retribution is ready, deal zero player damage, reflect `attemptedDamage * percent / 100`, set `retributionReady = false`, set its remaining cooldown, and grant 1000ms invulnerability. When the cooldown reaches zero, set ready true.

- [ ] **Step 4: Make explosion centers distinct only after evolution**

Ordinary explosion uses `{player.position}` only. Evolved explosion uses five centers separated by `range + 1`. Collect target ids in a set before damaging so each target receives at most one hit.

- [ ] **Step 5: Verify and commit**

```powershell
cmake --build build-balance --target MapWarSkillTests
ctest --test-dir build-balance --output-on-failure
git add src/model/combat/CombatSystem.cpp src/model/world/GameWorld.h src/model/world/GameWorld.cpp tests/model/tst_skills.cpp
git commit -m "feat: rebalance base skills and damage timing"
```

## Task 5: Add Evolutions And Reanimated Allies

**Files:**
- Create: `src/model/ai/AllyAiSystem.h`
- Create: `src/model/ai/AllyAiSystem.cpp`
- Modify: `src/model/progression/SkillSystem.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Modify: `CMakeLists.txt`
- Test: `tests/model/tst_skills.cpp`

- [ ] **Step 1: Write failing evolution tests**

```cpp
void piercingLanceTravelsTenAndExtendsThroughLandingEnemies()
{
    GameWorld world(30, 5);
    world.setPlayerPosition({2, 2});
    world.evolveForTesting(EvolutionId::PiercingLance);
    world.player().attackPower = 10;
    world.addEnemy({12, 2});
    world.addEnemy({13, 2});
    QVERIFY(world.tryPlayerDash(Direction::Right));
    QCOMPARE(world.player().position, Point({14, 2}));
    QCOMPARE(world.score(), std::int64_t(70));
}

void poisonKillCreatesFullHealthInheritedAllyAfterReanimation()
{
    GameWorld world(10, 10);
    world.evolveForTesting(EvolutionId::Reanimation);
    const int id = world.addEnemy({4, 4});
    Unit &enemy = world.enemyByIdForTesting(id);
    enemy.hp = 1;
    enemy.poisonDps = 50;
    enemy.poisonRemainingMs = 3000;
    enemy.poisonOwnerId = world.player().id;
    const int inheritedAttack = enemy.attackPower;
    const int inheritedMoveCooldown = enemy.moveCooldownMs;
    world.tick(1000);
    QCOMPARE(world.allies().size(), size_t(1));
    QCOMPARE(world.allies().front().hp, world.allies().front().maxHp);
    QCOMPARE(world.allies().front().attackPower, inheritedAttack);
    QCOMPARE(world.allies().front().moveCooldownMs, inheritedMoveCooldown);
}

void reanimatedAllyMovesTowardAndAttacksNearestHostile()
{
    GameWorld world(12, 6);
    const int allyId = world.addAllyForTesting({2, 2});
    const int nearId = world.addEnemy({5, 2});
    world.addEnemy({10, 2});

    world.stepAllyAiForTesting(allyId);
    QCOMPARE(world.allyByIdForTesting(allyId).position, Point({3, 2}));
    world.stepAllyAiForTesting(allyId);
    QCOMPARE(world.allyByIdForTesting(allyId).position, Point({4, 2}));
    world.stepAllyAiForTesting(allyId);
    QCOMPARE(world.enemyByIdForTesting(nearId).hp,
             world.enemyByIdForTesting(nearId).maxHp
                 - world.allyByIdForTesting(allyId).attackPower);
    QCOMPARE(world.score(),
             std::int64_t(world.allyByIdForTesting(allyId).attackPower));
}
```

`stepAllyAiForTesting()` resets only that ally's action timer and delegates one decision to the production `AllyAiSystem`; it must not duplicate target selection or damage logic.

- [ ] **Step 2: Apply evolutions exactly once**

`PiercingLance` unlocks dash and sets its evolution flag. `ArtIsExplosion` unlocks explosion and sets its flag. `Reanimation` unlocks poison, sets at least 50 DPS, and sets its flag. Remove selected evolutions permanently from future milestone pools.

- [ ] **Step 3: Implement ally conversion and AI**

On a poison kill of `UnitKind::NormalEnemy`, copy the defeated unit, allocate a new stable id, set `kind = Ally`, `faction = Player`, `ownerId = player.id`, restore full HP, clear poison/attack state, and add it to `m_allies`. Each ally chooses the nearest hostile by Manhattan distance, moves one passable unoccupied cell toward it, and attacks when adjacent. Its actual damage is credited to the player-faction score but awards no experience. Hostile normal enemies choose the nearest target among the player and living allies.

- [ ] **Step 4: Verify and commit**

```powershell
cmake --build build-balance --target MapWarSkillTests
ctest --test-dir build-balance --output-on-failure
git add CMakeLists.txt src/model/ai/AllyAiSystem.h src/model/ai/AllyAiSystem.cpp src/model/progression/SkillSystem.cpp src/model/world/GameWorld.h src/model/world/GameWorld.cpp tests/model/tst_skills.cpp
git commit -m "feat: add skill evolutions and reanimated allies"
```

## Task 6: Rebalance Normal Enemy Spawning

**Files:**
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Modify: `src/controller/GameController.cpp`
- Test: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Write failing spawn and scale tests**

```cpp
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
```

- [ ] **Step 2: Replace spawn formulas and initial placements**

Use `BalanceConfig::spawnIntervalMs`, `targetEnemyCount`, `spawnWaveSize`, `spawnMinDistance`, and `spawnMaxDistance`. Move initial enemy placement entirely into `GameWorld::initializeEncounter()` and place 12 enemies at evenly distributed offsets with radii 16 through 22. `GameController::seedPrototypeWorld()` may generate terrain, but it must call the model method instead of constructing units or deciding balance values.

- [ ] **Step 3: Replace enemy scaling**

```cpp
const int difficulty = m_elapsedMs / BalanceConfig::enemyDifficultyStepMs;
enemy.level = 1 + difficulty;
enemy.maxHp = BalanceConfig::enemyInitialHp + difficulty * BalanceConfig::enemyHpPerDifficulty;
enemy.hp = enemy.maxHp;
enemy.attackPower = BalanceConfig::enemyInitialAttack + difficulty * BalanceConfig::enemyAttackPerDifficulty;
enemy.experienceReward = BalanceConfig::enemyInitialExperience
    + difficulty * BalanceConfig::enemyExperiencePerDifficulty;
enemy.moveCooldownMs = BalanceConfig::enemyMoveCooldownMs;
enemy.attackCooldownMs = BalanceConfig::enemyAttackCooldownMs;
```

- [ ] **Step 4: Verify and commit**

```powershell
cmake --build build-balance --target MapWarWorldTests
ctest --test-dir build-balance --output-on-failure
git add src/model/world/GameWorld.h src/model/world/GameWorld.cpp src/controller/GameController.cpp tests/model/tst_gameworld.cpp
git commit -m "balance: reduce enemy count and accelerate stat growth"
```

## Task 7: Add 3x3 Bosses, Obstacle Crushing, And Cross Attacks

**Files:**
- Create: `src/model/ai/BossSystem.h`
- Create: `src/model/ai/BossSystem.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Modify: `src/model/core/TileMap.cpp`
- Modify: `CMakeLists.txt`
- Create: `tests/model/tst_boss.cpp`

- [ ] **Step 1: Write failing boss tests**

```cpp
static void advanceToLevel(GameWorld &world, int targetLevel)
{
    while (world.playerLevel() < targetLevel) {
        world.addExperienceForTesting(
            world.playerExperienceToNextLevel() - world.playerExperience());
        if (world.isUpgradeChoicePending()) {
            QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        }
    }
}

void bossesSpawnOnceAtFiftyAndOneHundred()
{
    GameWorld world(80, 80, 42u);
    advanceToLevel(world, 49);
    QCOMPARE(world.bosses().size(), size_t(0));
    advanceToLevel(world, 50);
    QCOMPARE(world.bosses().size(), size_t(1));
    QCOMPARE(world.bosses().front().maxHp, 1000);
    world.evaluateLevelMilestonesForTesting();
    QCOMPARE(world.bosses().size(), size_t(1));
    advanceToLevel(world, 100);
    QCOMPARE(world.bosses().size(), size_t(2));
    QCOMPARE(world.bosses().back().maxHp, 3000);
}

void bossOccupiesNineCellsAndMovesOnSlowCooldown()
{
    GameWorld world(30, 30);
    const int id = world.addBossForTesting({10, 10}, 1000);
    QCOMPARE(world.occupiedCells(world.bossByIdForTesting(id)).size(), size_t(9));
    QCOMPARE(world.bossByIdForTesting(id).moveCooldownMs, 1200);
    QVERIFY(world.isOccupied({9, 9}));
    QVERIFY(world.isOccupied({11, 11}));
}

void bossCrushesStoneAcrossItsThreeByThreeFootprint()
{
    GameWorld world(30, 30);
    const int id = world.addBossForTesting({10, 10}, 1000);
    for (int y = 9; y <= 11; ++y) {
        world.map().setTile({12, y}, TileType::Stone);
    }
    QVERIFY(world.moveBossForTesting(id, Direction::Right));
    for (int y = 9; y <= 11; ++y) {
        QCOMPARE(world.map().tileAt({12, y}), TileType::Floor);
    }
}

void bossCrossUsesThreeWideSixLongArms()
{
    const std::vector<Point> cells = BossSystem::crossCells({10, 10});
    QVERIFY(std::find(cells.begin(), cells.end(), Point{10, 4}) != cells.end());
    QVERIFY(std::find(cells.begin(), cells.end(), Point{9, 4}) != cells.end());
    QVERIFY(std::find(cells.begin(), cells.end(), Point{16, 11}) != cells.end());
    QVERIFY(std::find(cells.begin(), cells.end(), Point{7, 7}) == cells.end());
}

void bossContactAndCrossRespectTheirTelegraphs()
{
    GameWorld world(30, 30);
    world.player().maxHp = world.player().hp = 500;
    world.setPlayerPosition({10, 4});
    const int id = world.addBossForTesting({10, 10}, 1000);

    world.startBossCrossForTesting(id);
    QCOMPARE(world.crossTelegraphs().size(), size_t(1));
    world.tick(749);
    QCOMPARE(world.player().hp, 500);
    world.tick(1);
    QCOMPARE(world.player().hp, 350);
    QCOMPARE(world.player().poisonDps, 50);
    QCOMPARE(world.player().poisonRemainingMs, 3000);

    world.player().poisonDps = 0;
    world.player().poisonRemainingMs = 0;
    world.setPlayerPosition({10, 8});
    world.startBossContactForTesting(id, world.player().id);
    world.tick(499);
    QCOMPARE(world.player().hp, 350);
    world.tick(1);
    QCOMPARE(world.player().hp, 250);
}

void bossTargetsNearestPlayerSideUnitAndCleansUpOnDeath()
{
    GameWorld world(30, 30);
    world.setPlayerPosition({2, 2});
    world.addAllyForTesting({17, 20});
    const int id = world.addBossForTesting({20, 20}, 1000);
    world.stepBossAiForTesting(id);
    QCOMPARE(world.bossByIdForTesting(id).position, Point({19, 20}));

    world.damageBossForTesting(id, world.player().id, 1200);
    QCOMPARE(world.bosses().size(), size_t(0));
    QVERIFY(!world.isOccupied({19, 20}));
    QCOMPARE(world.score(), std::int64_t(1000));
}
```

Add test-only entry points `evaluateLevelMilestonesForTesting()`, `startBossCrossForTesting()`, `startBossContactForTesting()`, `stepBossAiForTesting()`, and `damageBossForTesting()` beside the existing model test helpers. Each must delegate to the production milestone/AI/combat transition, so these tests do not maintain a second implementation.

- [ ] **Step 2: Represent footprint occupancy**

Treat `position` as the center cell. `occupiedCells(unit)` returns one cell for normal units and the 3x3 square for bosses. Rebuild occupancy with every footprint cell. Player/allies/enemies cannot enter any occupied boss cell; boss movement checks bounds and other units but ignores stone passability.

- [ ] **Step 3: Implement boss spawning and movement**

At level 50 call `spawnBoss(1000)` once; at level 100 call `spawnBoss(3000)` once. Search radii 16..22 for a 3x3 in-bounds footprint without units. Before moving a boss, set every stone in its next footprint to floor, then move one cell toward the nearest player-side target.

- [ ] **Step 4: Implement contact and cross attacks**

The boss contacts a target adjacent to its footprint, winds up 500ms, then deals 100 damage. Independently, every 6000ms it records a 750ms telegraph event containing `BossSystem::crossCells(center)`. At completion, every player-side unit in those cells takes 150 damage and receives 50 DPS poison for 3000ms.

Register the focused test target in `CMakeLists.txt`:

```cmake
add_mapwar_test(MapWarBossTests tests/model/tst_boss.cpp)
```

- [ ] **Step 5: Verify and commit**

```powershell
cmake --build build-balance --target MapWarBossTests
ctest --test-dir build-balance --output-on-failure
git add CMakeLists.txt src/model/ai/BossSystem.h src/model/ai/BossSystem.cpp src/model/world/GameWorld.h src/model/world/GameWorld.cpp src/model/core/TileMap.cpp tests/model/tst_boss.cpp
git commit -m "feat: add level-gated three-cell bosses"
```

## Task 8: Expose Score, Allies, Bosses, Cards, And Telegraphs To QML

**Files:**
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Modify: `src/controller/SnapshotMapper.h`
- Modify: `src/controller/SnapshotMapper.cpp`
- Modify: `src/view/Main.qml`
- Modify: `src/view/GameScene.qml`
- Modify: `src/view/components/HudPanel.qml`
- Modify: `src/view/components/SkillCardOverlay.qml`
- Modify: `src/view/components/BossHealthBar.qml`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Add failing controller snapshot tests**

```cpp
void controllerPublishesScoreAsInt64()
{
    GameController controller(42u);
    const int propertyIndex = controller.metaObject()->indexOfProperty("score");
    QVERIFY(propertyIndex >= 0);
    QCOMPARE(controller.property("score").metaType().id(), QMetaType::LongLong);
}

void mapperDistinguishesAlliesAndThreeCellBosses()
{
    GameWorld world(30, 30);
    world.addAllyForTesting({5, 5});
    world.addBossForTesting({10, 10}, 1000);
    const QVariantList units = SnapshotMapper::visibleUnits(world, 15, 15);

    const auto ally = findSnapshotByType(units, "ally");
    QCOMPARE(ally.value("faction").toString(), QString("player"));
    const auto boss = findSnapshotByType(units, "boss");
    QCOMPARE(boss.value("footprintSize").toInt(), 3);

    const QVariantMap activeBoss = SnapshotMapper::activeBoss(world);
    QCOMPARE(activeBoss.value("hp").toInt(), 1000);
    QCOMPARE(activeBoss.value("maxHp").toInt(), 1000);
}

void mapperPublishesEvolutionNamesAndCrossWarnings()
{
    GameWorld world(30, 30);
    world.evolveForTesting(EvolutionId::PiercingLance);
    const int bossId = world.addBossForTesting({10, 10}, 1000);
    world.startBossCrossForTesting(bossId);

    const QVariantMap skills = SnapshotMapper::skillStatus(world);
    QCOMPARE(skills.value("dashName").toString(), QString::fromUtf8("贯穿之枪"));
    const QVariantList warnings = SnapshotMapper::crossTelegraphs(world);
    QVERIFY(!warnings.isEmpty());
    QVERIFY(warnings.front().toMap().contains("worldX"));
    QVERIFY(warnings.front().toMap().contains("remainingMs"));
}
```

Define `findSnapshotByType()` as a local test helper that iterates the list and fails the test if the requested type is absent.

- [ ] **Step 2: Extend unit snapshots**

Every snapshot includes `id`, `type`, `faction`, `worldX`, `worldY`, `hp`, `maxHp`, `level`, and `footprintSize`. Append allies and bosses separately instead of labeling all non-player units as enemies. Add controller API `Q_PROPERTY(qint64 score READ score NOTIFY stateChanged)`, `Q_INVOKABLE QVariantMap activeBoss() const`, and `Q_INVOKABLE QVariantList crossTelegraphs() const`; each delegates to the model or `SnapshotMapper` without gameplay mutation.

- [ ] **Step 3: Update the HUD and cards**

Add `分数 <score>` to the player HUD. Locked skills display `未解锁`. Use controller-supplied names so evolved dash reads `贯穿之枪`. Card descriptions show exact current-to-next values. At evolution milestones the overlay contains only evolution cards and supports a one-card level-60 choice.

- [ ] **Step 4: Render boss information and warnings**

Render bosses as 3x3 rectangles, allies in a player-side color, and telegraphed cross cells as translucent warning tiles. When a boss exists, show a top-centered bar with its current and maximum HP; if two bosses coexist, show the lower-id living boss first.

- [ ] **Step 5: Verify and commit**

```powershell
cmake --build build-balance --target MapWar MapWarControllerTests MapWar_qmllint
ctest --test-dir build-balance --output-on-failure
git add src/controller/GameController.h src/controller/GameController.cpp src/controller/SnapshotMapper.h src/controller/SnapshotMapper.cpp src/view tests/controller/tst_gamecontroller.cpp
git commit -m "feat: expose progression allies and bosses in the HUD"
```

## Task 9: Release Verification

**Files:**
- Modify: `docs/game-balance.md`
- Modify: `tests/model/tst_gameworld.cpp`
- Modify: `tests/model/tst_progression.cpp`
- Modify: `tests/model/tst_skills.cpp`
- Modify: `tests/model/tst_boss.cpp`
- Modify: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Run deterministic progression simulations**

```cpp
static void advanceToLevelLeavingChoicePending(GameWorld &world, int targetLevel)
{
    while (world.playerLevel() < targetLevel) {
        if (world.isUpgradeChoicePending()) {
            QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));
        }
        world.addExperienceForTesting(
            world.playerExperienceToNextLevel() - world.playerExperience());
    }
}

void evolutionDeckShrinksAtTenThirtyAndSixty()
{
    GameWorld world(80, 80, 123u);
    advanceToLevelLeavingChoicePending(world, 10);
    QCOMPARE(world.pendingSkillOptions().size(), size_t(3));
    QVERIFY(std::all_of(world.pendingSkillOptions().begin(), world.pendingSkillOptions().end(),
        [](const SkillCard &card) { return card.isEvolution; }));
    QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));

    advanceToLevelLeavingChoicePending(world, 30);
    QCOMPARE(world.pendingSkillOptions().size(), size_t(2));
    QVERIFY(world.chooseSkillUpgrade(world.pendingSkillOptions().front().id));

    advanceToLevelLeavingChoicePending(world, 60);
    QCOMPARE(world.pendingSkillOptions().size(), size_t(1));
    QVERIFY(world.pendingSkillOptions().front().isEvolution);
}

void bossMilestonesAndLevelCapAreIdempotent()
{
    GameWorld world(80, 80, 456u);
    const std::array<std::pair<int, size_t>, 5> checkpoints = {{
        {10, 0}, {30, 0}, {50, 1}, {60, 1}, {100, 2}
    }};
    for (const auto &[level, bossCount] : checkpoints) {
        advanceToLevelLeavingChoicePending(world, level);
        QCOMPARE(world.bosses().size(), bossCount);
    }
    world.addExperienceForTesting(1000000);
    world.evaluateLevelMilestonesForTesting();
    QCOMPARE(world.playerLevel(), 100);
    QCOMPARE(world.bosses().size(), size_t(2));
}
```

Place the evolution test in `tst_skills.cpp` and the milestone/cap test in `tst_boss.cpp`; reuse one shared test-helper header if both suites need the level-advance loop.

- [ ] **Step 2: Synchronize the Chinese balance reference**

Review `docs/game-balance.md` against `BalanceConfig.h` and the passing tests. It must contain the player/experience formulas, normal-enemy formulas, all base card increments and limits, evolution behavior, ally inheritance, both Boss stat blocks, score ownership, and UI-visible values. Remove any design value that was superseded during implementation.

```powershell
rg -n "玩家成长|普通敌人|基础技能|技能进化|Boss|分数统计|界面必须展示" docs/game-balance.md
rg -n "constexpr|player.*Cooldown|targetEnemyCount|spawnWaveSize" src/model/progression/BalanceConfig.h
```

Expected: every shipped constant and formula has one matching Chinese explanation, with no contradictory old value.

- [ ] **Step 3: Run the complete automated gate**

```powershell
cmake -S . -B build-balance -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.11.0/msvc2022_64 -DCMAKE_MAKE_PROGRAM=C:/Qt/Tools/Ninja/ninja.exe
cmake --build build-balance --target MapWar MapWarWorldTests MapWarProgressionTests MapWarSkillTests MapWarBossTests MapWarControllerTests MapWar_qmllint
ctest --test-dir build-balance --repeat until-fail:20 --output-on-failure
```

Expected: app and tests build, QML lint exits successfully, and twenty consecutive test runs pass.

- [ ] **Step 4: Run manual gameplay acceptance**

Verify locked skills at level 1; three base cards at level 5; evolution-only candidate counts 3/2/1 at levels 10/30/60; score changes for direct/poison/reflection/allied attacks; reanimated ally targeting; boss spawn and bar at levels 50/100; obstacle crushing; visible cross telegraph; player level cap; and no duplicate explosion damage.

- [ ] **Step 5: Commit**

```powershell
git add docs/game-balance.md tests/model tests/controller
git commit -m "docs: finalize tested game balance reference"
```

---

## Self-Review

- Coverage: normal-enemy count/speed/stats/growth, level cap, score, no level-up healing, attack/cooldown curves, locked skills, five-level base cards, 10/30/60 evolutions, uncapped numerical skills, explicit cooldown/range limits, three evolved mechanics, allies, two 3x3 bosses, obstacle crushing, cross attacks, and boss HUD are all mapped to tasks and tests.
- Explicit assumptions: ordinary-enemy numbers, boss combat numbers, cross arm geometry, evolution unlocking, level-60 one-card behavior, score ownership, and ally rewards are locked at the top so they can be reviewed before implementation.
- Type consistency: `PlayerSkillState`, `SkillCard`, `CardEffect`, `EvolutionId`, `Faction`, and `UnitKind` use the same names across model, controller, tests, and QML-facing mapping.
