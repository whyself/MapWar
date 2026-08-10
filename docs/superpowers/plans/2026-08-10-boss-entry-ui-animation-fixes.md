# Boss Entry, Difficulty, And Combat Presentation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make the Boss encounter readable and deterministic: reserve HUD space, add a damage multiplier difficulty setting, defer level-50/100 Bosses until card selection, play a falling Boss landing with damage/knockback/stone destruction, use a 4x4 Boss footprint, unify elite visuals with ordinary enemies, and remove combat presentation artifacts and evolved-bomb frame stalls.

**Architecture:** The model owns Boss entry and landing state, authoritative damage, knockback, stone removal, and one-shot presentation events. SnapshotMapper exposes those events and the 4x4/entry metadata; QML only interpolates the fall and consumes strip-based effects. Existing ordinary slime strips remain the sole enemy/elite/Boss source, while small deterministic PNG strips are generated for the independent Boss-entry and stone-break effects and previewed as GIFs.

**Tech Stack:** C++17/Qt 6 (`GameWorld`, `GameController`, `SnapshotMapper`), QML/Canvas (`Main.qml`, `GameScene.qml`), Qt Quick Controls, Python 3/Pillow for deterministic strips and GIF previews, CTest and unittest.

---

### Task 1: Reserve HUD space and expose the damage multiplier

**Files:**
- Modify: `src/view/components/HudPanel.qml`, `src/view/components/BossHealthBar.qml`
- Modify: `src/view/components/StartMenu.qml`, `src/view/Main.qml`
- Modify: `src/model/world/GameWorld.h`, `src/model/world/GameWorld.cpp`
- Modify: `src/controller/GameController.h`, `src/controller/GameController.cpp`
- Test: `tests/model/tst_progression.cpp`, `tests/controller/tst_gamecontroller.cpp`

- [ ] Add `GameWorld::damageMultiplier()` and `setDamageMultiplier(double)` clamped to `0.1..5.0`; pass it through `GameController::startNewGame(experienceMultiplier, openingDrawCount, damageMultiplier)` while preserving the existing one- and two-argument overloads.
- [ ] Apply the multiplier only to hostile damage: `damagePlayer`, hostile attacks against allies, Boss area damage, and Boss contact damage use rounded positive scaled damage; player/ally damage remains unchanged.
- [ ] Add `selectedDamageMultiplier` to `Main.qml`, wire a `damageMultiplierSelected` signal through `StartMenu.qml`, and add a compact slider/readout beside the existing experience multiplier on the difficulty page.
- [ ] Move the side HUD panels below the Boss bar whenever a Boss exists (`panelTopMargin = 120`, talent panel below the shifted modules); make the Boss bar width responsive so it cannot collide with the window edges.
- [ ] Test clamping, start-game propagation, hostile damage scaling, and source-level difficulty/HUD bindings.

### Task 2: Defer Boss milestones and implement a 4x4 landing lifecycle

**Files:**
- Modify: `src/model/progression/BalanceConfig.h`, `src/model/core/Unit.h`, `src/model/core/Unit.cpp`
- Modify: `src/model/world/GameWorld.h`, `src/model/world/GameWorld.cpp`, `src/model/ai/BossSystem.cpp`
- Modify: `src/controller/SnapshotMapper.h`, `src/controller/SnapshotMapper.cpp`, `src/controller/GameController.h`, `src/controller/GameController.cpp`
- Test: `tests/model/tst_boss.cpp`, `tests/controller/tst_gamecontroller.cpp`

- [ ] Change `bossSize` to `4`, make `occupiedCells` generate the complete footprint instead of a hard-coded 3x3, and keep all Boss collision/target checks based on those cells.
- [ ] Add `bossEntryRemainingMs`/`bossEntryDurationMs` to `Unit` and `bossEntryDurationMs = 900` to `BalanceConfig`; Bosses spawned at level 50/100 start in entry state and cannot move, contact-attack, or area-attack until landing.
- [ ] Make `spawnBossForReachedLevel()` return without spawning while a skill-card choice is pending; call it after `chooseSkillUpgrade()` and `skipSkillUpgrade()` clear the final pending choice so both level 50 and 100 spawn after the draw.
- [ ] Add `BossArrivalEvent` and `BossLandingEvent` with sequence, Boss id, position, landing duration/radius, and destroyed stone cells. Spawn emits arrival; the entry timer emits landing exactly once.
- [ ] On landing, clear stone cells in the authoritative radius-8 circle, apply the Boss landing damage, and push every player, ally, and enemy inside that circle outward to a passable unoccupied cell. Rebuild occupancy after displacement and remove killed allies/enemies.
- [ ] Expose the two events and Boss entry metadata through `GameController` and `SnapshotMapper`; use a fractional telegraph center for the even 4x4 footprint so the warning is centered on the rendered Boss.
- [ ] Test 16-cell Boss occupancy, deferred level-50/100 spawning, entry blocking, landing stone removal, landing damage, and displacement of player/ally/enemy.

### Task 3: Render Boss entry, rock break, clearer 4x4 telegraph, and elite ordinary-slime presentation

**Files:**
- Modify: `src/view/Main.qml`, `src/view/GameScene.qml`, `src/view/BattleArt.js`
- Modify: `src/view/assets/...` resource list in `CMakeLists.txt`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] Load `boss-entry-strip-v1.png` and `stone-break-strip-v1.png`, consume arrival/landing events, invalidate tile snapshots after stone destruction, and expire the effects in `updateAnimations`.
- [ ] Draw the Boss’s ordinary slime move/attack strips for every enemy (including elite) and Boss; use the Boss 4x4 draw bounds, interpolate the Boss downward from six tiles above the landing point, and remove the white `hit` circle around slime/Boss sprites.
- [ ] Make the seismic warning visibly readable without a fill block: add a brighter authoritative radius boundary, stronger paired rings, and preserve the clipped distributed crack field and dirt shards.
- [ ] Batch evolved-bomb detonation centers into one Canvas path/clip operation (`drawManhattanDetonationBatch`) and store one effect per cast, preventing five simultaneous bombs from issuing five independent expensive paint passes.
- [ ] Clamp the horizontal slime sprite draw envelope and use a stable attack anchor so the left-facing elongated frame cannot leave a right-side protrusion.
- [ ] Add source-contract tests for the 4x4 scale, no hit-circle drawing, elite ordinary branch, batch detonation path, and new event properties.

### Task 4: Generate and verify the native strips and GIF previews

**Files:**
- Create: `tools/art/build_boss_event_assets.py`
- Create: `src/view/assets/effects/boss-entry-strip-v1.png`, `src/view/assets/effects/stone-break-strip-v1.png`
- Modify: `tools/art/build_animation_previews.py`, `docs/art-assets.md`, `CMakeLists.txt`
- Create: `output/animation-previews/boss-entry-runtime.gif`, `output/animation-previews/stone-break-runtime.gif`, `output/animation-previews/boss-attack-ordinary-slime-4x4.gif`

- [ ] Generate fixed-size transparent one-row strips from deterministic Pillow geometry: an eight-frame cyan/amber descending impact for the Boss and a six-frame split-rock fragment burst that starts from the existing rock art palette.
- [ ] Build GIF previews from those exact strip frames, update the Boss preview to 4x4, and keep the seismic preview free of any brown rectangular fill.
- [ ] Validate frame count, cell dimensions, transparent borders, nonempty frames, and native source reuse with the existing Python asset tests plus focused new assertions.

### Task 5: Unify victory presentation and finalize verification/package

**Files:**
- Modify: `src/view/components/VictoryOverlay.qml`
- Modify: `tests/controller/tst_gamecontroller.cpp`
- Output: `dist/MapWar-menu-victory-release-win64/MapWar.exe`

- [ ] Replace the green plain victory rectangle/Labels/Buttons with the same dark `CyberPanel`/`FrostMenuButton` language used by the in-game overlays, retaining all score/time/death/multiplier data.
- [ ] Run `python -m unittest discover -s tests -v`, `ctest --test-dir build-final -C Release --output-on-failure`, and the Release build with the Qt/Visual Studio environment.
- [ ] Back up the previous packaged executable under `output/`, copy the new Release executable over the final package, compare SHA-256 hashes, and launch it for a three-second smoke check.

