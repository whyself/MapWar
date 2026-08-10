# Combat Animation Feedback Fixes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make reanimated allies visibly attack with their completed runtime sheet, replace the costly retribution transition with a gated lightweight flash, and show poison by tinting the complete slime sprite purple without status text.

**Architecture:** Gameplay remains authoritative in `GameWorld`; it publishes an ordinary `CombatEvent` whenever an ally attacks. QML consumes that event to select the existing directional ally attack sheet, while retribution uses its dedicated event and one short local ring effect. Poison remains a render-time asset switch driven by `poisonRemainingMs`, using deterministic pre-tinted copies of the six ordinary slime runtime strips.

**Tech Stack:** C++20, Qt 6/QML Canvas, Qt Test, Python 3, Pillow.

---

### Task 1: Publish Reanimated Ally Attacks

**Files:**
- Modify: `src/model/world/GameWorld.cpp`
- Test: `tests/model/tst_skills.cpp`

- [ ] **Step 1: Write the failing event contract test**

```cpp
void allyAttackPublishesCombatEventForAnimation()
{
    GameWorld world(12, 8);
    const int allyId = world.addAllyForTesting({2, 2});
    const int enemyId = world.addEnemy({3, 2});
    world.enemyByIdForTesting(enemyId).hp = 100;

    world.stepAllyAiForTesting(allyId);

    QVERIFY(world.lastCombatEvent().has_value());
    QCOMPARE(world.lastCombatEvent()->attackerId, allyId);
    QCOMPARE(world.lastCombatEvent()->targetId, enemyId);
    QCOMPARE(world.lastCombatEvent()->direction, Direction::Right);
}
```

- [ ] **Step 2: Run the focused test and verify it fails**

Run: `build-release/MapWarSkillTests.exe allyAttackPublishesCombatEventForAnimation`

Expected: FAIL because `GameWorld::stepAlly()` currently applies damage without calling `recordCombatEvent()`.

- [ ] **Step 3: Record direction and the attack before erasing a killed target**

```cpp
Direction direction = Direction::Right;
if (targetPoint.x < ally.position.x) direction = Direction::Left;
else if (targetPoint.y < ally.position.y) direction = Direction::Up;
else if (targetPoint.y > ally.position.y) direction = Direction::Down;
const AttackResult result = CombatSystem::attack(ally, target);
recordCombatEvent(ally, target, direction);
```

- [ ] **Step 4: Rebuild and run the focused test**

Run: `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build-release --target MapWarSkillTests`

Run: `build-release/MapWarSkillTests.exe allyAttackPublishesCombatEventForAnimation`

Expected: PASS and QML receives the same 420 ms attack state used by ordinary slimes.

### Task 2: Replace Retribution Transition With A Gated Flash

**Files:**
- Modify: `src/view/Main.qml`
- Modify: `src/view/GameScene.qml`
- Modify: `src/view/BattleArt.js`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Add source-contract assertions**

```cpp
QVERIFY(main.contains(QStringLiteral("if (!status.retributionUnlocked)")));
QVERIFY(!main.contains(QStringLiteral("thornsBursts.push")));
QVERIFY(!art.contains(QStringLiteral("createRadialGradient")));
QVERIFY(!art.contains(QStringLiteral("globalCompositeOperation = \"lighter\"")));
```

- [ ] **Step 2: Remove the generic player hit ring**

In `processCombatEvent()`, resolve the target unit and add `hitEffects[event.targetId]` only when the target is not the player. This prevents an ordinary unblocked hit from impersonating retribution.

- [ ] **Step 3: Gate and enqueue only genuine retribution events**

```qml
const status = gameController.skillStatus()
if (!status.retributionUnlocked) {
    if (event.sequence) lastRetributionSequence = event.sequence
    return
}
retributionFlashes.push({
    worldX: event.playerWorldX,
    worldY: event.playerWorldY,
    ttl: 180,
    duration: 180
})
```

- [ ] **Step 4: Draw a local two-ring flash without gradients or shadows**

`BattleArt.drawRetributionFlash()` draws one white core ring and one silver-gold expanding ring. It uses only `arc()` and `stroke()`, lasts 180 ms, and never draws a beam to the attacker.

- [ ] **Step 5: Run controller source tests**

Run: `build-release/MapWarControllerTests.exe`

Expected: retribution source-contract assertions pass; any pre-existing unrelated HUD assertion is reported separately.

### Task 3: Use Full-Sprite Purple Poison Assets

**Files:**
- Modify: `tools/art/build_poisoned_slime_assets.py`
- Modify: `src/view/assets/characters/*-poison-v1.png` (generated)
- Test: `tests/art/test_character_animation_assets.py`

- [ ] **Step 1: Add poison asset assertions**

For every non-transparent pixel in each poison sheet, assert that purple chroma dominates (`red > green`, `blue > green`) while dimensions and alpha match its normal source exactly.

- [ ] **Step 2: Make the deterministic tint cover every visible pixel**

Map source luminance between deep violet `(45, 12, 74)` and lavender `(236, 184, 255)`. Preserve alpha exactly and retain only a small amount of source luminance, not source hue.

- [ ] **Step 3: Regenerate all six runtime poison sheets**

Run: `python tools/art/build_poisoned_slime_assets.py`

Expected: six `*-poison-v1.png` files are rebuilt, and QML automatically restores normal sheets when `poisonRemainingMs` reaches zero.

- [ ] **Step 4: Verify no poison status text is rendered**

Run: `rg -n '中毒|POISON' src/view`

Expected: no result.

### Task 4: Build Exact Runtime-Asset GIFs And Verify

**Files:**
- Modify: `tools/art/build_animation_previews.py`
- Create: `output/animation-previews/reanimated-ally-attack-runtime.gif`
- Create: `output/animation-previews/retribution-flash-runtime.gif`
- Create: `output/animation-previews/poisoned-slime-move-runtime.gif`
- Create: `output/animation-previews/poisoned-slime-attack-runtime.gif`

- [ ] **Step 1: Match runtime timing**

Use six 70 ms frames for 420 ms slime attacks, and six 30 ms frames for the 180 ms retribution flash. Crop only the exact PNG cells referenced by QML and use nearest-neighbour resizing.

- [ ] **Step 2: Include exact runtime context**

The ally GIF shows all four rows from `slime-reanimated-attack-4dir-v2.png`. The poison GIFs show normal and purple runtime strips side by side. The retribution GIF uses the idle hero frame from `hero-idle-4dir-v2.png` under the same two-ring formula as `BattleArt.js`.

- [ ] **Step 3: Generate previews**

Run: `python tools/art/build_animation_previews.py`

Expected: all four requested GIFs exist under `output/animation-previews/` and loop without blank frames.

- [ ] **Step 4: Run complete verification**

Run: `python -m unittest tests.art.test_character_animation_assets tests.art.test_effect_animation_assets -v`

Run: `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build-release --output-on-failure`

Run: `C:/Qt/Tools/CMake_64/bin/cmake.exe --build build-release --target MapWar`

Expected: asset/model/controller tests pass except any explicitly identified pre-existing unrelated failure; Release executable rebuilds successfully.

## Self-Review

- Spec coverage: ally attack event, lightweight gated retribution, removal of poison text, full-body purple state, automatic restoration, native runtime-image GIF previews, and matching durations are all covered.
- Placeholder scan: no deferred implementation placeholders remain.
- Type consistency: `CombatEvent`, `Direction`, QML `retributionFlashes`, six-frame sheets, and durations match the existing project contracts.
