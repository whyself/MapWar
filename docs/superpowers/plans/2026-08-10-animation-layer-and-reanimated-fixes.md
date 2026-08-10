# Animation Layer And Reanimated Fixes Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Remove contact-sheet remnants from runtime character sheets, make reanimated allies use stable direction and attack timing, and eliminate the obsolete dash trail layer while preserving gameplay movement.

**Architecture:** Keep the authoritative world snapshot responsible for status values, keep QML responsible for presentation state, and keep deterministic Pillow normalization responsible for raster cleanup. The dash event continues to interpolate the unit position, but no longer renders a second line beneath the hero. Directional ally frames use the existing four-row six-frame native sheets with a fixed feet anchor.

**Tech Stack:** Qt 6/C++17, QML Canvas, JavaScript drawing helpers, Python 3, Pillow, QtTest, CTest.

---

### Task 1: Lock down status and animation source contracts

**Files:**
- Modify: `tests/controller/tst_gamecontroller.cpp`
- Modify: `tests/art/test_character_animation_assets.py`
- Modify: `tests/art/test_effect_animation_assets.py`

- [ ] Add a controller-source test that requires enemy snapshots to expose `poisonDps` and `poisonRemainingMs`, ally snapshots to expose a direction-ready animation marker, and `GameScene.qml` to select poison sources for any poisoned enemy.
- [ ] Add Pillow fixture tests for the bottom disconnected-component cleaner and assert that the right-facing dash row has no component entirely in the final four pixels.
- [ ] Add a source contract test for `drawManhattanDetonation` that rejects radial gradients, shadows, and additive compositing and requires the zigzag helper.
- [ ] Run the focused tests and record the expected failures before implementation.

### Task 2: Normalize native reanimated sheets

**Files:**
- Modify: `tools/art/build_character_animation_assets.py`
- Create: `src/view/assets/characters/slime-reanimated-move-4dir-v2.png`
- Create: `src/view/assets/characters/slime-reanimated-attack-4dir-v3.png`

- [ ] Reuse the existing deterministic edge-island cleaner for the reanimated sheets, removing only small components imported from adjacent contact-sheet rows while preserving the dominant slime and attached attack sparks.
- [ ] Rebuild the move/attack runtime PNGs from the existing native references, verify 192x192 cells, transparent edge, row anchor `(96,174)`, and inspect the resulting sheets. The hero dash PNG remains unchanged.

### Task 3: Make reanimated ally presentation stable

**Files:**
- Modify: `src/view/Main.qml`
- Modify: `src/view/GameScene.qml`
- Modify: `src/controller/SnapshotMapper.cpp`

- [ ] Include `moveDirection` (and a stable `animationKind` value) in every ally snapshot so a newly spawned ally does not inherit an enemy's stale presentation state.
- [ ] Cache ally direction by id in `Main.qml`; update it only on a real world move or a combat event, and retain it after the attack ends.
- [ ] In `GameScene.qml`, choose the move or attack sheet from that cached direction, use the native six-frame timing, and remove per-direction/per-frame scale multipliers that amplify the sheet's deliberate pose changes.
- [ ] Keep the feet anchor at `0.92 * tileSize`, use one draw scale for all directions, and use a small idle bob only after the move/attack interval has ended.

### Task 4: Remove obsolete dash drawing and simplify explosion

**Files:**
- Modify: `src/view/GameScene.qml`
- Modify: `src/view/BattleArt.js`
- Modify: `tools/art/build_animation_previews.py`

- [ ] Delete the normal and advanced dash trail drawing loop from `GameScene.qml`; keep only dash position interpolation and the native hero dash sheet.
- [ ] Replace `drawManhattanDetonation` with clipped, low-count zigzag polylines per authoritative Manhattan cell. Use only `beginPath`, `lineTo`, `strokeStyle`, `lineWidth`, and alpha; do not call `createRadialGradient`, set `shadowBlur`, or set `globalCompositeOperation`.
- [ ] Add a GIF preview that composites the exact runtime hero cell and the same zigzag geometry used by the Canvas implementation.
- [ ] Inspect the GIF and source sheets with the local image viewer.

### Task 5: Verify and package

**Files:**
- Modify: `docs/art-assets.md` only if asset versions or cleanup rules need recording.

- [ ] Run all Python art tests, configure/build the release tree, and run all CTest targets.
- [ ] Launch the rebuilt executable for a smoke test, then update `dist/MapWar-menu-victory-release-win64` with the new executable and Qt runtime DLLs without deleting user backups.
- [ ] Re-run the packaged smoke test and report the package path, hashes, and preview GIF paths.
