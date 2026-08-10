# Opening Draw Count Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Add a 0–10 configurable opening ordinary-card draw count under Difficulty Settings, defaulting to 1 and leaving later level-up draw rules unchanged.

**Architecture:** GameWorld owns the opening draw sequence so card-pool rules are enforced in the model. GameController forwards the selected count when creating a new run, while QML stores the menu selection and exposes an integer SpinBox. Each completed opening choice immediately creates the next ordinary three-card choice until the configured count is exhausted.

**Tech Stack:** C++17, Qt 6, QML, Qt Test, CMake/Ninja.

---

### Task 1: Model opening draw sequence

**Files:**
- Modify: `tests/model/tst_progression.cpp`
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`

- [ ] Add tests for zero opening draws, multiple chained ordinary draws, and clamping above ten.
- [ ] Run `MapWarProgressionTests` and confirm the new tests fail before implementation.
- [ ] Change `initializeEncounter` to accept an opening draw count with default 1.
- [ ] Track remaining opening draws and create only base-pool cards for the sequence.
- [ ] Run `MapWarProgressionTests` and confirm green.

### Task 2: Controller and menu wiring

**Files:**
- Modify: `tests/controller/tst_gamecontroller.cpp`
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Modify: `src/view/Main.qml`
- Modify: `src/view/components/StartMenu.qml`

- [ ] Add controller/QML contract tests for the two-argument new-game API and 0–10 setting.
- [ ] Run `MapWarControllerTests` and confirm failure before implementation.
- [ ] Add `startNewGame(double, int)` while retaining the existing one-argument overload with default behavior of one opening draw.
- [ ] Add `selectedOpeningDrawCount` to Main.qml and pass it to `StartMenu` and `startNewGame`.
- [ ] Add an integer `SpinBox` from 0 through 10 under Difficulty Settings and explain that zero skips opening cards.
- [ ] Run controller tests and then the full test suite.

### Task 3: Release packaging

**Files:**
- Update generated release under `dist/MapWar-menu-victory-release-win64/`

- [ ] Build the Release target.
- [ ] Overwrite the existing packaged `MapWar.exe` and rerun `windeployqt`.
- [ ] Verify build/package SHA-256 match and smoke-launch the packaged executable.
