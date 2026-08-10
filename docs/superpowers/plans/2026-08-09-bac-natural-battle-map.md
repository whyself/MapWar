# BAC Natural Battle Map Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the temporary generated meadow atlas with a bright natural battlefield assembled from the selected B grass, A stone, and C flora packs.

**Architecture:** Keep each source family in a separate generated atlas so its license and visual role remain traceable. Render an opaque PixAdvent grass tile first, then overlay either a transparent Cainos stone obstacle or a transparent Mochii flora decoration using deterministic world-coordinate hashes.

**Tech Stack:** Python 3 + Pillow for deterministic pixel-art processing, Qt 6 QML Canvas for rendering, CMake/Qt resources, Qt Test for regression verification.

---

### Task 1: Deterministic BAC atlas builder

**Files:**
- Create: `tools/art/build_bac_natural_terrain.py`
- Create: `tests/art/test_bac_natural_terrain.py`
- Create: `src/view/assets/map/terrain-natural-grass-atlas-v1.png`
- Create: `src/view/assets/map/terrain-natural-stone-atlas-v1.png`
- Create: `src/view/assets/map/terrain-natural-flora-atlas-v1.png`

- [ ] **Step 1: Add tests for atlas geometry and alpha contracts**

```python
assert grass.size == (168, 84)
assert stone.size == (168, 84)
assert flora.size == (168, 84)
assert grass.getchannel("A").getextrema() == (255, 255)
assert stone.getchannel("A").getextrema()[0] == 0
assert flora.getchannel("A").getextrema()[0] == 0
```

- [ ] **Step 2: Verify the tests fail before the builder exists**

Run: `python -m unittest tests.art.test_bac_natural_terrain -v`

Expected: import or missing-output failure.

- [ ] **Step 3: Build eight 42×42 variants per atlas**

The builder must normalize every source to a native 42×42 canvas. Preserve Cainos stone detail at approximately 32 pixels, and locally redraw one-pixel grass blades, flower tips, texture and highlights instead of enlarging a lower-resolution logical tile. Grass uses PixAdvent cells from the bright green terrain region, stone uses Cainos row 15 rock cells, and flora uses Mochii flower/berry/tall-grass cells. Recolour only luminance/saturation ranges needed to produce bright natural greens, warm neutral stone, red/white/yellow flowers, and readable shadows.

- [ ] **Step 4: Generate atlases and pass the image tests**

Run: `python tools/art/build_bac_natural_terrain.py`

Run: `python -m unittest tests.art.test_bac_natural_terrain -v`

Expected: all tests pass and all atlases are exactly 168×84.

### Task 2: QML layered terrain rendering

**Files:**
- Modify: `src/view/GameScene.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Register all three atlases as Qt resources**

Use the aliases:

```cmake
assets/map/terrain-natural-grass-atlas-v1.png
assets/map/terrain-natural-stone-atlas-v1.png
assets/map/terrain-natural-flora-atlas-v1.png
```

- [ ] **Step 2: Load all atlas images in `GameScene.qml`**

Set the fixed atlas contract to four columns, two rows, 42-pixel cells, and eight variants.

- [ ] **Step 3: Draw deterministic layers**

For every tile, draw grass first. For `stone` tiles draw one stone variant. For floor tiles, draw flora only on a bounded hash subset so open ground remains readable; reserve two variants for tall central clumps and keep all decoration inside the tile centre.

- [ ] **Step 4: Keep the existing fallback readable**

Use `#7fcf63` for unloaded grass and `#a5a091` for unloaded stone; do not introduce blue/cyan terrain tint.

### Task 3: Verification and licensing

**Files:**
- Create: `docs/art-assets.md`

- [ ] **Step 1: Document source roles and licenses**

Record official source links, the selected BAC assignment, attribution requirements, and the fact that original source packs are not compiled into the executable.

- [ ] **Step 2: Configure and build the release target**

Run: `cmake --build build-release --config Release`

Expected: `MapWar.exe` builds without QML resource errors.

- [ ] **Step 3: Run the existing test suite**

Run: `ctest --test-dir build-release -C Release --output-on-failure`

Expected: all existing tests pass.

- [ ] **Step 4: Launch and visually inspect the battlefield**

Confirm that grass is bright natural green, rocks remain recognisable obstacles, flowers include red accents, tall clumps sit centrally, tiles stay 42 pixels at every window size, and no blue terrain border remains.
