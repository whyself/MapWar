# Protagonist Combat Animation System Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the placeholder player block with a four-direction assassin animation set, add readable poison/counter/dash/reanimated-slime effects, and turn Explosion into a delayed blue flash-bomb cast whose visual cells exactly match gameplay damage.

**Architecture:** Keep authoritative timing and damage in `GameWorld`; expose cast and detonation events through `SnapshotMapper` and `GameController`; let `Main.qml` convert those events into short-lived presentation states. Keep `GameScene.qml` responsible for ordering and input, while a new `BattleArt.js` owns Canvas sprite sampling and effect drawing. Raster character sheets use a fixed 192×192 cell and a stable feet anchor so no frame can clip or jump.

**Tech Stack:** C++17, Qt 6 Quick/QML Canvas, JavaScript, Qt Test, Python 3 + Pillow, built-in image generation with local chroma-key removal.

---

## Locked visual and timing contract

| System | Contract |
|---|---|
| Direction order | row 0 down/front, row 1 left, row 2 right, row 3 up/back |
| Hero cell | 192×192 RGBA, feet anchor `(96, 174)`, 8 px transparent safety edge |
| Hero idle | 4 rows × 4 frames, 900 ms loop; breathing and scarf motion only |
| Hero move | 4 rows × 6 frames, 240 ms per grid step |
| Hero attack | 4 rows × 6 frames, 300 ms; blade arc remains inside the 192 px cell |
| Hero dash | 4 rows × 6 frames, 250 ms; body sheet plus code-drawn afterimages |
| Normal dash | cyan-silver afterimages, one-cell-wide trail |
| Piercing Lance | brighter silver-cyan lance line along the complete traveled path, repeated hit flashes, same body frames |
| Poison | violet-blue liquid motes, two orbiting droplets and a soft body rim; no text label |
| Retribution | 180 ms silver-white cross flash at the player, then a thin return streak to the attacker |
| Reanimated slime | pale ice-blue body, silver rim, small gold soul rune; same four-direction movement/attack timing as ordinary slime |
| Flash-bomb fuse | 650 ms from cast acceptance to damage |
| Flash-bomb flight | 0–420 ms throw arc, 420–650 ms ground charge pulse |
| Basic Explosion | one bomb lands at the cast origin |
| Art Is Explosion | five bombs land at origin and the four cardinal centers at `range + 1` cells |
| Blast geometry | Manhattan diamond: every cell satisfying `abs(dx) + abs(dy) <= range` |
| Friendly safety | Explosion never damages the player or allies |

## File structure

- Create `src/view/BattleArt.js`: sprite row/frame selection, fixed-anchor drawing, afterimages, poison, counter flash, bomb arc, diamond telegraph, and detonation drawing.
- Create `tools/art/build_character_animation_assets.py`: normalize image-generation contact sheets into fixed 192 px RGBA cells without per-frame recentering.
- Create `tests/art/test_character_animation_assets.py`: geometry, alpha-edge, palette, and stable-anchor checks.
- Create `src/view/assets/characters/hero-idle-4dir-v2.png`: 4×4 runtime sheet.
- Create `src/view/assets/characters/hero-move-4dir-v2.png`: 6×4 runtime sheet.
- Create `src/view/assets/characters/hero-attack-4dir-v2.png`: 6×4 runtime sheet.
- Create `src/view/assets/characters/hero-dash-4dir-v2.png`: 6×4 runtime sheet.
- Create `src/view/assets/characters/slime-reanimated-move-4dir-v1.png`: 6×4 ally movement sheet.
- Create `src/view/assets/characters/slime-reanimated-attack-4dir-v1.png`: 6×4 ally attack sheet.
- Modify `src/model/progression/BalanceConfig.h`: add the 650 ms fuse constant.
- Modify `src/model/world/GameWorld.h`: add cast/detonation event types and pending-cast state.
- Modify `src/model/world/GameWorld.cpp`: begin a cast immediately, apply damage only when the fuse expires, and retain the cast-origin centers.
- Modify `src/controller/SnapshotMapper.h/.cpp`: map cast and detonation events to QML.
- Modify `src/controller/GameController.h/.cpp`: expose the two new event snapshots.
- Modify `src/view/Main.qml`: maintain hero states and bomb presentation state, process new events, and reset them on a new run.
- Modify `src/view/GameScene.qml`: load the new sheets and route player/ally/effect drawing through `BattleArt.js`.
- Modify `CMakeLists.txt`: package the JS helper and six new runtime sheets.
- Modify `tests/model/tst_gameworld.cpp`: verify delayed damage, five-center evolution, exact range, stone timing, and friendly safety.
- Modify `tests/controller/tst_gamecontroller.cpp`: verify event payloads and event sequence stability.

### Task 1: Freeze the animation asset contract

**Files:**
- Create: `tests/art/test_character_animation_assets.py`
- Create: `tools/art/build_character_animation_assets.py`

- [ ] **Step 1: Write the failing asset test**

```python
from pathlib import Path
import unittest
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
ASSET_DIR = ROOT / "src" / "view" / "assets" / "characters"

SHEETS = {
    "hero-idle-4dir-v2.png": (4, 4),
    "hero-move-4dir-v2.png": (6, 4),
    "hero-attack-4dir-v2.png": (6, 4),
    "hero-dash-4dir-v2.png": (6, 4),
    "slime-reanimated-move-4dir-v1.png": (6, 4),
    "slime-reanimated-attack-4dir-v1.png": (6, 4),
}

class CharacterAnimationAssetTest(unittest.TestCase):
    def test_runtime_sheets_have_fixed_rgba_cells_and_clear_edges(self) -> None:
        for name, (columns, rows) in SHEETS.items():
            with Image.open(ASSET_DIR / name) as image:
                self.assertEqual((columns * 192, rows * 192), image.size)
                self.assertEqual("RGBA", image.mode)
                alpha = image.getchannel("A")
                for row in range(rows):
                    for column in range(columns):
                        cell = alpha.crop((column * 192, row * 192,
                                           (column + 1) * 192, (row + 1) * 192))
                        self.assertIsNotNone(cell.getbbox())
                        self.assertEqual(0, cell.crop((0, 0, 192, 8)).getextrema()[1])
                        self.assertEqual(0, cell.crop((0, 184, 192, 192)).getextrema()[1])
                        self.assertEqual(0, cell.crop((0, 0, 8, 192)).getextrema()[1])
                        self.assertEqual(0, cell.crop((184, 0, 192, 192)).getextrema()[1])

if __name__ == "__main__":
    unittest.main()
```

- [ ] **Step 2: Run the test and verify it fails because the sheets do not exist**

Run: `python -m unittest tests.art.test_character_animation_assets -v`

Expected: `FileNotFoundError` for `hero-idle-4dir-v2.png`.

- [ ] **Step 3: Add the deterministic normalizer**

Implement `build_sheet(source, destination, columns, rows)` so it splits the source into equal cells, computes one union alpha box per direction row, applies one scale and offset to every frame in that row, anchors the union at `(96, 174)`, and writes an RGBA sheet. Do not center each frame independently, because that creates visible foot jitter.

```python
def build_sheet(source: Path, destination: Path, columns: int, rows: int) -> Path:
    with Image.open(source).convert("RGBA") as image:
        source_cell_w = image.width // columns
        source_cell_h = image.height // rows
        output = Image.new("RGBA", (columns * 192, rows * 192))
        for row in range(rows):
            frames = [image.crop((column * source_cell_w, row * source_cell_h,
                                  (column + 1) * source_cell_w, (row + 1) * source_cell_h))
                      for column in range(columns)]
            boxes = [frame.getchannel("A").getbbox() for frame in frames]
            boxes = [box for box in boxes if box is not None]
            union = (min(box[0] for box in boxes), min(box[1] for box in boxes),
                     max(box[2] for box in boxes), max(box[3] for box in boxes))
            scale = min(176 / (union[2] - union[0]), 166 / (union[3] - union[1]))
            for column, frame in enumerate(frames):
                resized = frame.resize((round(source_cell_w * scale),
                                        round(source_cell_h * scale)), Image.Resampling.NEAREST)
                union_left = round(union[0] * scale)
                union_bottom = round(union[3] * scale)
                x = 96 - round((union[0] + union[2]) * scale / 2)
                y = 174 - union_bottom
                output.alpha_composite(resized, (column * 192 + x, row * 192 + y))
        destination.parent.mkdir(parents=True, exist_ok=True)
        output.save(destination)
    return destination
```

- [ ] **Step 4: Commit the contract before generating art**

```powershell
git add tests/art/test_character_animation_assets.py tools/art/build_character_animation_assets.py
git commit -m "test: define character animation sheet contract"
```

### Task 2: Generate and normalize the four-direction hero sheets

**Files:**
- Reference: `src/view/assets/characters/hero-directional-master-v1.png`
- Create: `src/view/assets/characters/hero-idle-4dir-v2.png`
- Create: `src/view/assets/characters/hero-move-4dir-v2.png`
- Create: `src/view/assets/characters/hero-attack-4dir-v2.png`
- Create: `src/view/assets/characters/hero-dash-4dir-v2.png`

- [ ] **Step 1: Generate the idle contact sheet using the concept image as identity reference**

Use the built-in image tool with this exact normalized prompt:

```text
Use case: stylized-concept
Asset type: high-density pixel-art game character animation contact sheet
Input images: Image 1 is the identity, armor, palette, and proportion reference
Primary request: the same handsome hooded assassin in four directional idle animations
Subject: preserve the navy hood, white hair, black face covering, silver segmented armor, cyan eyes, cyan accents, and twin short blades
Style/medium: crisp high-resolution pixel art, deliberate pixel clusters, no antialias blur
Composition/framing: exactly four rows ordered front/down, left, right, back/up; exactly four equal frames per row; identical feet anchor and body scale in every frame; subtle breathing and scarf movement only
Scene/backdrop: perfectly flat solid #FF00FF chroma-key background
Constraints: no labels, no grid lines, no shadows, no extra weapons, no redesign, no frame touches the cell edge, generous equal padding
Avoid: pose drift, changing handedness, cropped blades, transparent-looking armor, painterly rendering, black background
```

- [ ] **Step 2: Generate move, attack, and dash as three separate assets**

Use the same identity and chroma constraints. Each prompt uses exactly four rows ordered down/left/right/up and exactly six equal frames per row. Move shows a complete footstep cycle; attack shows wind-up, slash, follow-through, and recovery; dash shows crouch, launch, compressed travel silhouette, and recovery. The dash sheet contains no trail, because `BattleArt.js` draws direction-correct afterimages from actual travel distance.

- [ ] **Step 3: Remove chroma and normalize the four sheets**

For each generated source run the installed chroma helper first, then the row-union normalizer. Use `--edge-contract 1` only if visual inspection shows a magenta fringe.

Run: `python C:/Users/11588/.codex/skills/.system/imagegen/scripts/remove_chroma_key.py --input <generated-source> --out <rgba-master> --auto-key border --soft-matte --transparent-threshold 12 --opaque-threshold 220 --despill`

Expected: RGBA masters with transparent corners and no magenta pixels around armor or blades.

- [ ] **Step 4: Run asset tests**

Run: `python -m unittest tests.art.test_character_animation_assets -v`

Expected: six tests are not yet possible because ally sheets are absent, but all four hero sheets individually satisfy cell size and clear-edge checks.

- [ ] **Step 5: Inspect frame previews before integration**

Create four GIF previews at native 192 px cell size. Verify that feet do not slide during idle, blade tips never clip during attack, and the back/up row never reuses the front face.

### Task 3: Create the reanimated slime faction treatment

**Files:**
- Reference: `src/view/assets/characters/slime-action-master-v1.png`
- Create: `src/view/assets/characters/slime-reanimated-move-4dir-v1.png`
- Create: `src/view/assets/characters/slime-reanimated-attack-4dir-v1.png`

- [ ] **Step 1: Generate the reanimated movement sheet**

```text
Use case: stylized-concept
Asset type: high-density pixel-art game ally animation contact sheet
Input images: Image 1 is the slime anatomy, face, and softness reference
Primary request: the same cute slime after being revived by Reanimation as a clearly friendly battle ally
Subject: soft round body, no teeth, pale ice-blue translucent core, silver outer rim, one small gold soul rune floating inside, cyan eyes, calm determined expression
Style/medium: crisp high-resolution pixel art matching the enemy slime sheets
Composition/framing: exactly four rows ordered front/down, left, right, back/up; exactly six equal movement frames per row; identical ground anchor and body scale
Scene/backdrop: perfectly flat solid #FF00FF chroma-key background
Constraints: no halo outside the safety padding, no text, no grid lines, no weapon, no dark undead green, no horror elements, no cropped body
```

- [ ] **Step 2: Generate the matching attack sheet**

Use six frames per direction: squash, lean, extend toward the target, impact squash, retract, settle. Keep the body inside the cell and let only code-side translation cross into the target cell, preventing sprite overlap from being baked into the sheet.

- [ ] **Step 3: Normalize and run the complete art test**

Run: `python -m unittest tests.art.test_character_animation_assets -v`

Expected: PASS; all six runtime sheets are RGBA, use fixed 192 px cells, and keep eight transparent pixels on every edge.

### Task 4: Make Explosion an authoritative delayed cast

**Files:**
- Modify: `src/model/progression/BalanceConfig.h`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Test: `tests/model/tst_gameworld.cpp`

- [ ] **Step 1: Write failing world tests**

Add tests that unlock Explosion, place one enemy at distance one, cast, and assert its HP is unchanged at 649 ms and reduced at 650 ms. Add an evolved test with enemies at the origin center and each cardinal center. Add a friendly-safety assertion that player and ally HP do not change. Add a stone assertion that the stone remains during the fuse and is destroyed only at evolved detonation.

```cpp
void explosionDamageWaitsForTheFlashBombFuse()
{
    GameWorld world(20, 20, 7);
    world.setPlayerPosition({10, 10});
    world.unlockSkillForTesting(CardEffect::UnlockExplosion);
    const int enemyId = world.addEnemy({11, 10});
    const int hpBefore = world.enemyByIdForTesting(enemyId).hp;

    QVERIFY(world.tryPlayerExplosion());
    QCOMPARE(world.enemyByIdForTesting(enemyId).hp, hpBefore);
    world.tick(BalanceConfig::flashBombFuseMs - 1);
    QCOMPARE(world.enemyByIdForTesting(enemyId).hp, hpBefore);
    world.tick(1);
    QVERIFY(world.enemyByIdForTesting(enemyId).hp < hpBefore);
}
```

- [ ] **Step 2: Run the world test and verify immediate damage fails it**

Run: `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build-release -C Release -R MapWarWorldTests --output-on-failure`

Expected: FAIL because `tryPlayerExplosion()` currently damages the enemy immediately.

- [ ] **Step 3: Add cast and detonation state**

Add `BalanceConfig::flashBombFuseMs = 650`. Add immutable public event payloads and a private pending cast:

```cpp
struct ExplosionEvent {
    int sequence = 0;
    Point origin;
    std::vector<Point> centers;
    int range = 1;
    int fuseMs = 0;
    bool evolved = false;
};

struct PendingExplosionCast {
    Point origin;
    std::vector<Point> centers;
    int range = 1;
    int remainingMs = BalanceConfig::flashBombFuseMs;
    bool evolved = false;
};
```

`tryPlayerExplosion()` must validate readiness, snapshot the origin/centers/range, start cooldown immediately, record the cast event, and return without damage. `tick()` decrements the pending fuse and calls `detonatePendingExplosion()` exactly once at zero. `detonatePendingExplosion()` performs the existing enemy/boss/stone logic against the snapshotted centers and records a detonation event after damage.

- [ ] **Step 4: Run the focused and full model tests**

Run: `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build-release -C Release -R MapWarWorldTests --output-on-failure`

Expected: PASS.

### Task 5: Expose cast and detonation events to QML

**Files:**
- Modify: `src/controller/SnapshotMapper.h`
- Modify: `src/controller/SnapshotMapper.cpp`
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write failing controller assertions**

Verify a successful `controller.explosion()` exposes a cast payload with `fuseMs == 650`, `range`, `evolved`, and a `centers` list, while detonation remains empty until `controller.update(650)`. Verify repeated reads keep the same sequence.

- [ ] **Step 2: Add mapper functions with a shared payload shape**

```cpp
QVariantMap SnapshotMapper::explosionEvent(const std::optional<ExplosionEvent> &event)
{
    QVariantMap result;
    if (!event) return result;
    QVariantList centers;
    for (const Point center : event->centers)
        centers.push_back(QVariantMap{{"worldX", center.x}, {"worldY", center.y}});
    result["sequence"] = event->sequence;
    result["originWorldX"] = event->origin.x;
    result["originWorldY"] = event->origin.y;
    result["centers"] = centers;
    result["range"] = event->range;
    result["fuseMs"] = event->fuseMs;
    result["evolved"] = event->evolved;
    return result;
}
```

Expose `lastExplosionCastEvent()` and `lastExplosionDetonationEvent()` as `Q_INVOKABLE QVariantMap` methods on `GameController`.

- [ ] **Step 3: Run controller tests**

Run: `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build-release -C Release -R MapWarControllerTests --output-on-failure`

Expected: PASS.

### Task 6: Add QML presentation state without changing gameplay authority

**Files:**
- Modify: `src/view/Main.qml`

- [ ] **Step 1: Add event cursors and presentation collections**

```qml
property int lastExplosionCastSequence: 0
property int lastExplosionDetonationSequence: 0
property var flashBombEffects: []
property var explosionEffects: []
readonly property int heroMoveAnimationDurationMs: 240
readonly property int heroAttackAnimationDurationMs: 300
```

Reset all four values in `resetRunPresentation()`.

- [ ] **Step 2: Track player movement and attack states**

In `refreshUnits()`, use `heroMoveAnimationDurationMs` for player units and the current slime duration for enemies/allies. In `processCombatEvent()`, use 300 ms for a player attacker, 420 ms for ordinary or reanimated slimes, and keep the event direction in `attackOffsets`.

- [ ] **Step 3: Replace the immediate explosion visual with event processing**

`triggerExplosion()` only calls `gameController.explosion()` and refreshes. `processExplosionCastEvent()` creates bomb-flight entries from the snapshotted event. `processExplosionDetonationEvent()` removes matching grounded bombs and creates one detonation entry per authoritative center. Never reconstruct centers from the current player position in QML.

- [ ] **Step 4: Freeze presentation while paused**

Only decrement hero actions, bomb fuse presentation, and detonation TTL inside the existing `if (!paused)` animation path, matching the paused world tick.

### Task 7: Implement fixed-anchor sprite and effect drawing

**Files:**
- Create: `src/view/BattleArt.js`
- Modify: `src/view/GameScene.qml`

- [ ] **Step 1: Add the fixed-anchor sprite sampler**

```javascript
.pragma library

var cellSize = 192
var directionRows = { "down": 0, "left": 1, "right": 2, "up": 3 }

function drawSheetFrame(ctx, source, frame, frameCount, direction,
                        footX, footY, drawSize, alpha) {
    var row = directionRows[direction] === undefined ? 0 : directionRows[direction]
    ctx.save()
    ctx.globalAlpha = alpha === undefined ? 1 : alpha
    ctx.drawImage(source, frame * cellSize, row * cellSize, cellSize, cellSize,
                  footX - drawSize / 2, footY - drawSize * 174 / 192,
                  drawSize, drawSize)
    ctx.restore()
}
```

- [ ] **Step 2: Add state selection**

Priority is death overlay, dash, attack, active movement window, idle. Idle frame uses wall-clock time only while the game is active; move/attack/dash use their own elapsed duration and clamp to the final frame.

- [ ] **Step 3: Add actual-path dash rendering**

Draw three afterimages sampled from the same direction/frame at 18%, 38%, and 62% behind the current eased head. For Piercing Lance, draw a 6 px silver core and 16 px translucent cyan outer line from start to current head, plus one diamond spark at every recorded enemy hit point available in the event payload.

- [ ] **Step 4: Add poison and retribution effects**

Poison uses two small violet droplets orbiting the poisoned unit plus a low-opacity cyan-violet rim. Retribution uses a centered four-point silver flash and a thin gold-white return streak. Remove the current solid purple body fill and square thorns border.

- [ ] **Step 5: Add bomb flight, telegraph, and detonation**

Bomb flight interpolates origin to center with horizontal linear motion and a vertical `-sin(progress * PI) * tileSize * 1.35` arc. Ground charge draws a small blue-white pulsing bomb. Telegraph every authoritative Manhattan cell at low opacity. Detonation fills those same cells blue-white for 80 ms, then emits a cyan circular sparkle burst inside the diamond; the circle is decorative only and never implies a larger damage radius.

### Task 8: Integrate the hero, ally, and effects in the render order

**Files:**
- Modify: `src/view/GameScene.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Package and load all assets**

Add the six sheets to `set_source_files_properties`, `RESOURCES`, and `Canvas.Component.onCompleted`. Import `BattleArt.js` as `BattleArt`.

- [ ] **Step 2: Use the hero sheet for player units**

Draw the hero at `tileSize * 2.35`, anchored to the center-bottom of the occupied cell. Do not apply the old rectangular stretch/lean to the hero; animation frames provide the pose. Preserve the existing camera interpolation and unit depth sort.

- [ ] **Step 3: Use reanimated slime sheets for ally units**

Render ally movement and attacks with the same direction and timing selection as ordinary slime. Keep HP bars but remove any additional letter badge. The gold rune and silver outline are the sole faction cue.

- [ ] **Step 4: Put effects in the correct layers**

Render order: terrain → boss warnings → bomb ground telegraphs → dash trails → depth-sorted units and afterimages → poison overlays → hit/retribution sparks → detonation flashes → death effects → HUD overlays. This keeps the bomb visible above grass but below the hero during the throw and prevents effect sprites from hiding enemies unnecessarily.

### Task 9: Verify visuals, gameplay, build, and release

**Files:**
- Modify: `docs/art-assets.md`
- Modify: `docs/game-balance.md`

- [ ] **Step 1: Run all tests**

Run: `C:/Qt/Tools/CMake_64/bin/ctest.exe --test-dir build-release -C Release --output-on-failure`

Expected: all five CTest targets pass.

Run: `python -m unittest tests.art.test_character_animation_assets -v`

Expected: PASS.

- [ ] **Step 2: Build the release executable**

```powershell
& cmd.exe /d /s /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul && "C:\Qt\Tools\CMake_64\bin\cmake.exe" --build "D:\Projects\MapWar\build-release" --config Release --parallel'
```

Expected: `MapWar.exe` builds without QML resource or C++ errors.

- [ ] **Step 3: Perform the visual QA matrix**

At 960×640 and a maximized window, verify all four idle, movement, attack, and dash directions; basic and evolved bomb casts; exact range-one and maximum-range diamonds; poison on moving and attacking slimes; retribution while facing every direction; reanimated ally movement/attack; overlapping ordinary slimes; and Piercing Lance through multiple enemies. Record short GIFs for any frame-clipping defect and fix the source sheet rather than adding per-direction runtime offsets.

- [ ] **Step 4: Document the final asset prompts and timings**

Record the final built-in image prompts, source concept role, runtime sheet geometry, frame order, and animation durations in `docs/art-assets.md`. Record `flashBombFuseMs = 650` and the Manhattan blast rule in `docs/game-balance.md`.

- [ ] **Step 5: Replace the packaged release only after the running process is closed**

Check for a running `MapWar.exe`, copy the verified executable and updated resources into `dist/MapWar-menu-victory-release-win64`, run `windeployqt`, smoke-launch hidden for three seconds, and report the final executable SHA-256.

## Self-review

- Spec coverage: all four hero idle/move/attack/dash directions, clipping prevention, Piercing Lance, Retribution, poison, reanimated slime treatment, delayed basic bomb, five evolved bombs, blue flash style, friendly safety, and range/visual synchronization each map to a task above.
- Placeholder scan: no unspecified implementation step remains; asset prompts, frame geometry, event payloads, timing, commands, and expected results are explicit.
- Type consistency: the plan uses `ExplosionEvent` for both cast and detonation snapshots, `PendingExplosionCast` only inside `GameWorld`, and the same `centers/range/fuseMs/evolved` field names from C++ through QML.
