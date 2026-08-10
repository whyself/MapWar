# Ice Sea Soda Card Draw Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the plain skill-choice overlay with an animated three-card draw presentation whose cards, typography, colors, and controls match the Ice Sea Soda assassin-armour start-menu style.

**Architecture:** Keep gameplay decisions in `SkillSystem` unchanged. Extend `SnapshotMapper` with presentation-only metadata, put reusable card rendering and reveal motion in `IceSkillCard.qml`, and let `SkillCardOverlay.qml` own the responsive 960×640 canvas, stagger sequence, header, scrim, and skip action.

**Tech Stack:** Qt 6.11, QML/Qt Quick Controls/Qt Quick Shapes/Qt Quick Effects, C++17, Qt Test, CMake/Ninja.

---

### Task 1: Expose Card Presentation Metadata

**Files:**
- Modify: `src/controller/SnapshotMapper.cpp:167`
- Modify: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Add a failing controller contract test**

```cpp
void skillCardsExposeIceSeaPresentationMetadata()
{
    GameController controller(0xC0FFEEu);
    const QVariantList cards = controller.skillUpgradeOptions();
    QCOMPARE(cards.size(), 3);
    for (const QVariant &value : cards) {
        const QVariantMap card = value.toMap();
        QVERIFY(!card.value("category").toString().isEmpty());
        QVERIFY(!card.value("accentKey").toString().isEmpty());
        QVERIFY(!card.value("effectKey").toString().isEmpty());
        QVERIFY(!card.value("tierLabel").toString().isEmpty());
    }
}
```

- [ ] **Step 2: Run the focused test and verify it fails**

Run: `C:\Qt\Tools\CMake_64\bin\ctest.exe --test-dir build-release -C Release -R MapWarControllerTests --output-on-failure`

Expected: failure because the new metadata keys do not exist.

- [ ] **Step 3: Add metadata in the existing `CardEffect` switch**

Each switch arm must set `title`, `description`, `category`, `accentKey`, and `effectKey`; after the switch set `tierLabel` to `终极进化`, `技能解锁`, or `模块强化` using `isEvolution` and the title prefix.

- [ ] **Step 4: Rebuild and rerun the focused test**

Expected: `MapWarControllerTests` passes.

### Task 2: Build the Reusable Ice Armour Card

**Files:**
- Create: `src/view/components/IceSkillCard.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Register `IceSkillCard.qml` in the QML module**

Add a `QT_RESOURCE_ALIAS components/IceSkillCard.qml` entry and include the file in `QML_FILES`.

- [ ] **Step 2: Implement the card shell and semantic helpers**

The component exposes `cardData`, `cardIndex`, `revealEpoch`, and `chosen(int)`. It maps `accentKey` to the existing palette (`#5FE5FF`, `#718CF4`, `#86E6C3`, `#A998FF`, `#6FC6E8`) and renders a dark navy armour plate, silver inner border, cyan edge light, tier label, module category, title, description, shortcut number, and locked state.

- [ ] **Step 3: Implement the staggered reveal**

Use opacity/translation/scale for entry, then a two-stage Y-axis flip. Swap the card back to the front at 90 degrees and enable interaction only after reveal. Delays are `cardIndex * 70ms`; each card completes within 400ms after its delay.

- [ ] **Step 4: Add stable hover and press states**

Hover performs a card-draw motion: translate upward, scale to 1.025, intensify the edge light, and sweep a cyan highlight across the armour plate without changing layout bounds. Press uses a short scale transform. Locked cards remain visible but disabled and explain the unlock requirement.

### Task 3: Redesign the Overlay and Draw Sequence

**Files:**
- Modify: `src/view/components/SkillCardOverlay.qml`
- Modify: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Add a QML source contract test**

```cpp
void skillCardOverlayUsesIceSeaDrawPresentation()
{
    const QString overlay = readProjectSource(QStringLiteral("src/view/components/SkillCardOverlay.qml"));
    const QString card = readProjectSource(QStringLiteral("src/view/components/IceSkillCard.qml"));
    QVERIFY(overlay.contains(QStringLiteral("战术模块选择")));
    QVERIFY(overlay.contains(QStringLiteral("IceSkillCard")));
    QVERIFY(card.contains(QStringLiteral("Rotation")));
    QVERIFY(card.contains(QStringLiteral("终极进化")));
}
```

- [ ] **Step 2: Replace the old green overlay**

Use a navy scrim, top/bottom vignettes, cyan scan line, `NotoSansSC-VF.ttf`, a 960×640 uniformly scaled canvas, metallic heading, three centered cards, number-key hints, and a secondary Ice Sea styled skip button.

- [ ] **Step 3: Restart reveal when the offered cards change**

Increment `revealEpoch` in `onCardsChanged`; each card watches that value and restarts its reveal so opening consecutive draws does not reuse stale animation state.

- [ ] **Step 4: Verify interaction contracts**

When a selectable card is clicked, lock further input and enter a two-phase selection state. The selected card lifts and scales with a silver-cyan pulse and ice-ring effect; unselected cards retreat downward and fade. Then the selected card dissolves upward in a confirmation flash. Emit the existing numeric ID only after this exit animation completes so game state cannot remove the overlay early. Skip remains visible only for evolution choices, and keyboard shortcuts in `Main.qml` remain unchanged.

### Task 4: Build, Visual QA, and Release Packaging

**Files:**
- Update: `dist/MapWar-menu-victory-release-win64/MapWar.exe`
- Create: `output/qa/skill-card-overlay-ice-sea-v1.png`

- [ ] **Step 1: Build Release and run all tests**

Run the existing MSVC/CMake Release build, then `ctest --test-dir build-release -C Release --output-on-failure`.

Expected: all five tests pass.

- [ ] **Step 2: Launch a deterministic visual QA view**

Open the game at the initial card choice, capture the full overlay, and verify card fronts, locked state, evolution label, 1/2/3 affordances, card spacing, and no clipping at 960×640 and maximized size.

- [ ] **Step 3: Copy and smoke-test the packaged executable**

Overwrite `dist/MapWar-menu-victory-release-win64/MapWar.exe`, verify its SHA-256 matches `build-release/MapWar.exe`, launch it from the distribution directory, and confirm it remains running without QML errors.
