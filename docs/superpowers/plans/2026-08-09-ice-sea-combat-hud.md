# Ice Sea Combat HUD Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Replace the prototype combat HUD with a responsive Ice Sea Soda cyber-armour interface for player vitals, cooldown modules, invested talent ranks, and Boss health while removing camera and facing diagnostics.

**Architecture:** Keep `HudPanel.qml` as a full-screen, input-transparent layout shell and split each visual responsibility into focused QML components. Extend `SnapshotMapper` with presentation-ready talent and Boss data so QML renders state instead of reverse-engineering game balance. Use one reusable panel frame and one reusable progress bar for HP, experience, cooldowns, and Boss health.

**Tech Stack:** Qt 6.11, QML/Qt Quick, C++17, Qt Test, CMake/Ninja, existing `MetalText` and Ice Sea Soda assets.

---

## Approved visual direction

- Theme tokens: armour navy `#101B29`, deep surface `#07111D`, silver `#EAF4FA`, cyan `#5FE5FF`, indigo `#718CF4`.
- Boss danger accent: cold violet `#8E73FF` to magenta `#D767B2`; do not introduce the old green/red prototype palette.
- Restraint rule: no particle fields, rotating halos, or permanent bloom. Normal talents use one cyan charge bar; evolved talents retain their original gameplay names and only gain a silver `#EAF4FA` / muted gold `#D9B866` double edge plus one static halo line.
- Panels use 70–84% opaque navy, a 1 px silver-blue inner edge, a 2–3 px cyan status rail, clipped corner cuts, and very subtle scan highlights.
- Typography stays live QML text using the bundled Noto Sans SC font and `MetalText` only for headings and important numbers.
- Motion stays functional: 120–260 ms for state changes, 300–420 ms for trailing damage bars, no layout-changing animation.

## Target 960×640 layout

```text
┌────────────────────────────────────────────────────────────────────┐
│                           SCORE 090907                              │
│                              03:43                                 │
│                    BOSS / LV / HEALTH BAR                          │
│  PLAYER CORE                                      COMBAT MODULES   │
│  LV + HP armour bar                               Dash / cooldown   │
│  EXP sync bar                                     Blast / cooldown  │
│  ATK · APS · MOVE                                 Counter / charge  │
│                                                   ───────────────  │
│                                                   TALENT MATRIX     │
│                                                   V ━━━━━━━ LV.03  │
│                                                   X ━━━━━ DIVINE   │
│                                                                    │
│                         PLAY FIELD                                 │
│                                                                    │
└────────────────────────────────────────────────────────────────────┘
```

- Score: always top-centre at y=8, large tabular silver number.
- Time: always top-centre under score at y=34, smaller cyan text.
- Boss bar: centred under time at y=54, width 520, height 50; hidden when no Boss exists.
- Player core: top-left, width 292, height 154, top margin 112.
- Combat modules: top-right, width 292, height 214, top margin 112.
- Talent matrix: below combat modules, width 292, height 174, gap 10.
- All positions remain inside the existing uniformly scaled 960×640 scene, so maximising the window keeps proportions.

## Information policy

### Keep

- Level, current/max HP, experience progress, attack, attack rate, movement rate.
- Score and elapsed time in the fixed central top stack; deaths remain a quiet player-panel footer value.
- Dash, explosion, and retribution readiness/cooldown.
- Lifesteal, retribution, poison, explosion, and dash investment state.

### Remove

- Camera coordinates.
- Facing direction.
- Verbose text such as “total cooldown 5.0 seconds”; show `READY` or `0.8s` beside a visual bar.
- Native `ProgressBar` styling and the prototype green rectangles.

### Talent semantics

The existing `playerTokens`/`upgradeLevel` system is dormant (`upgradeCost()` returns 0 and `tryUpgrade()` returns false). The new panel therefore represents **card points already invested**, not an unspent currency.

Each family publishes a truthful total rank:

```text
lifesteal = unlock point + each +5% point
retribution = unlock point + each +50% power point + each -1s charge point
poison = unlock point + each +25 DPS point
explosion = unlock point + each +1 range point + each -1s charge point
dash = unlock point + each -0.5s charge point
```

The UI shows `LV.00`/`LOCK` when unavailable and an exact `LV.07` rank when invested. Each talent uses one continuous five-point charge bar for progress inside the current rank tier; rank 7 therefore displays `LV.07` with a 2/5 charge. Evolved skills retain the original names `贯穿之枪`、`爆炸就是艺术`、`秽土转生`, and only change to a restrained silver-gold frame.

---

### Task 1: Publish talent and Boss presentation data

**Files:**
- Modify: `src/controller/SnapshotMapper.cpp`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write failing talent-contract tests**

Add a controller test that unlocks representative skills and verifies the snapshot has five named talent families with `unlocked`, `rank`, and `evolved` fields:

```cpp
void skillStatusPublishesTalentMatrix()
{
    GameController controller(0xC0FFEEu);
    const QVariantList talents = controller.skillStatus()
        .value(QStringLiteral("talents")).toList();
    QCOMPARE(talents.size(), 5);
    for (const QVariant &value : talents) {
        const QVariantMap talent = value.toMap();
        QVERIFY(!talent.value(QStringLiteral("key")).toString().isEmpty());
        QVERIFY(!talent.value(QStringLiteral("name")).toString().isEmpty());
        QVERIFY(talent.contains(QStringLiteral("unlocked")));
        QVERIFY(talent.contains(QStringLiteral("rank")));
        QVERIFY(talent.contains(QStringLiteral("evolved")));
    }
}
```

- [ ] **Step 2: Run the focused test and confirm failure**

Run:

```powershell
cmake --build build-release --config Release --target MapWarControllerTests
$env:Path='C:\Qt\6.11.0\msvc2022_64\bin;'+$env:Path
build-release\MapWarControllerTests.exe skillStatusPublishesTalentMatrix
```

Expected: FAIL because `talents` is not present.

- [ ] **Step 3: Add presentation-ready talent maps**

In `SnapshotMapper::skillStatus`, derive invested ranks from `PlayerSkillState` and append:

```cpp
const PlayerSkillState &skills = world.skills();
const int lifestealRank = skills.lifestealUnlocked
    ? 1 + std::max(0, (skills.lifestealPercent - BalanceConfig::lifestealInitialPercent)
        / BalanceConfig::lifestealStepPercent) : 0;
const int retributionRank = skills.retributionUnlocked
    ? 1 + std::max(0, (skills.retributionPercent - BalanceConfig::retributionInitialPercent)
        / BalanceConfig::retributionPercentStep)
        + std::max(0, (BalanceConfig::retributionInitialCooldownMs
            - skills.retributionCooldownMs) / BalanceConfig::retributionCooldownStepMs) : 0;
const int poisonRank = skills.poisonUnlocked
    ? 1 + std::max(0, (skills.poisonDps - BalanceConfig::poisonInitialDps)
        / BalanceConfig::poisonDpsStep) : 0;
const int explosionRank = skills.explosionUnlocked
    ? 1 + std::max(0, skills.explosionRange - BalanceConfig::explosionInitialRange)
        + std::max(0, (BalanceConfig::explosionInitialCooldownMs
            - skills.explosionCooldownMs) / BalanceConfig::explosionCooldownStepMs) : 0;
const int dashRank = skills.dashUnlocked
    ? 1 + std::max(0, (BalanceConfig::dashInitialCooldownMs
        - skills.dashCooldownMs) / BalanceConfig::dashCooldownStepMs) : 0;

status[QStringLiteral("talents")] = QVariantList{
    QVariantMap{{"key", "lifesteal"}, {"name", QStringLiteral("吸血")},
        {"rune", "V"}, {"unlocked", skills.lifestealUnlocked},
        {"rank", lifestealRank}, {"evolved", false}},
    QVariantMap{{"key", "retribution"}, {"name", QStringLiteral("反击")},
        {"rune", "C"}, {"unlocked", skills.retributionUnlocked},
        {"rank", retributionRank}, {"evolved", false}},
    QVariantMap{{"key", "poison"}, {"name", skills.reanimation
            ? QStringLiteral("秽土转生") : QStringLiteral("毒素")},
        {"rune", "T"}, {"unlocked", skills.poisonUnlocked},
        {"rank", poisonRank}, {"evolved", skills.reanimation}},
    QVariantMap{{"key", "explosion"}, {"name", skills.artIsExplosion
            ? QStringLiteral("爆炸就是艺术") : QStringLiteral("爆破")},
        {"rune", "X"}, {"unlocked", skills.explosionUnlocked},
        {"rank", explosionRank}, {"evolved", skills.artIsExplosion}},
    QVariantMap{{"key", "dash"}, {"name", skills.piercingLance
            ? QStringLiteral("贯穿之枪") : QStringLiteral("冲刺")},
        {"rune", "D"}, {"unlocked", skills.dashUnlocked},
        {"rank", dashRank}, {"evolved", skills.piercingLance}}
};
```

- [ ] **Step 4: Extend the Boss snapshot**

Replace the generic Boss map with real level and attack timing fields:

```cpp
const QString bossName = boss.level >= 100
    ? QStringLiteral("深渊史莱姆王") : QStringLiteral("冰海巨型史莱姆");
return {{"id", boss.id}, {"name", bossName}, {"level", boss.level},
        {"hp", boss.hp}, {"maxHp", boss.maxHp},
        {"areaCooldownMs", BalanceConfig::bossAreaCooldownMs},
        {"areaCooldownRemainingMs", boss.bossAreaCooldownRemainingMs},
        {"areaWindupRemainingMs", boss.bossAreaWindupRemainingMs},
        {"worldX", boss.position.x}, {"worldY", boss.position.y}};
```

- [ ] **Step 5: Run the controller test suite**

Run `ctest --test-dir build-release -C Release --output-on-failure`.

Expected: all five test executables pass.

---

### Task 2: Build shared cyber-armour primitives

**Files:**
- Create: `src/view/components/CyberPanel.qml`
- Create: `src/view/components/CyberProgressBar.qml`
- Modify: `CMakeLists.txt`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Add source-contract tests**

Verify the panel and bar exist and do not use native `ProgressBar`:

```cpp
void combatHudUsesCyberArmourPrimitives()
{
    const QString panel = readProjectSource(QStringLiteral("src/view/components/CyberPanel.qml"));
    const QString bar = readProjectSource(QStringLiteral("src/view/components/CyberProgressBar.qml"));
    QVERIFY(panel.contains(QStringLiteral("#5FE5FF")));
    QVERIFY(panel.contains(QStringLiteral("#101B29")));
    QVERIFY(bar.contains(QStringLiteral("property real value")));
    QVERIFY(bar.contains(QStringLiteral("damageTailValue")));
    QVERIFY(!bar.contains(QStringLiteral("ProgressBar")));
}
```

- [ ] **Step 2: Implement `CyberPanel.qml`**

Expose `title`, `eyebrow`, `accent`, `contentMargins`, and a default content property. Render a navy gradient, silver inner border, cyan left rail, two small 45° corner cuts, and a 1 px top sheen. Keep opacity at 0.82 so the playfield remains readable.

- [ ] **Step 3: Implement `CyberProgressBar.qml`**

Expose:

```qml
property real from: 0
property real to: 1
property real value: 0
property real damageTailValue: value
property color fillColor: "#5FE5FF"
property color tailColor: "#EAF4FA"
property bool segmented: false
readonly property real ratio: Math.max(0, Math.min(1, (value - from) / Math.max(0.001, to - from)))
```

Use clipped rectangles for track, delayed damage tail, fill gradient, top highlight, and optional 10% segment ticks. Animate width only through a scale transform anchored left, duration 180 ms; animate the trailing value over 380 ms.

- [ ] **Step 4: Register both QML files in `CMakeLists.txt`**

Add resource aliases under `components/` and add both paths to the target `QML_FILES` list.

- [ ] **Step 5: Build to validate QML compilation**

Run the Release build. Expected: QML cache generation and `MapWar.exe` link succeed.

---

### Task 3: Redesign the player combat core

**Files:**
- Create: `src/view/components/TopRunStatus.qml`
- Create: `src/view/components/CombatCorePanel.qml`
- Modify: `src/view/components/HudPanel.qml`
- Modify: `src/view/Main.qml`
- Modify: `CMakeLists.txt`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write a failing diagnostic-removal test**

```cpp
void combatHudOmitsPrototypeDiagnostics()
{
    const QString hud = readProjectSource(QStringLiteral("src/view/components/HudPanel.qml"));
    QVERIFY(!hud.contains(QStringLiteral("摄像机")));
    QVERIFY(!hud.contains(QStringLiteral("面向")));
    QVERIFY(!hud.contains(QStringLiteral("facingDirection")));
}
```

- [ ] **Step 2: Implement `CombatCorePanel.qml`**

Implement `TopRunStatus.qml` first. It stays centred at the absolute top and contains only:

- `SCORE` plus a zero-padded tabular score at y=8.
- Formatted elapsed time at y=34.
- No opaque panel behind it; use one restrained dark text shadow for readability.

Then use `CyberPanel` for `CombatCorePanel.qml` with:

- Header: `ICE CORE` and `LV.` plus a two-digit level.
- HP: exact value plus a 14 px segmented cyan-to-indigo armour bar.
- Experience: `SYNC` plus percentage and a 6 px cyan bar.
- Footer chips: `ATK`, `APS`, `MOVE`; deaths sit in a lower-contrast second row.
- HP damage briefly flashes the panel border silver; experience gain sends one 220 ms sheen across the EXP bar.

- [ ] **Step 3: Convert `HudPanel.qml` into a layout shell**

Remove the old left rectangle, old right rectangle, nested `SkillCooldownBar`, the camera line, and the facing line. Anchor `TopRunStatus` at the central top. Anchor `CombatCorePanel` left/top with margins `12, 112` and pass controller/status values.

- [ ] **Step 4: Remove the obsolete HUD facing binding**

Delete `required property string facingDirection` from `HudPanel.qml` and delete this line from `Main.qml`:

```qml
facingDirection: root.facingDirection
```

Keep `root.facingDirection` itself because gameplay animation still uses it.

- [ ] **Step 5: Register, build, and run tests**

Expected: no `ProgressBar` remains in `HudPanel.qml`, and all tests pass.

---

### Task 4: Redesign cooldown modules

**Files:**
- Create: `src/view/components/SkillModuleRow.qml`
- Create: `src/view/components/CombatModulesPanel.qml`
- Modify: `src/view/components/HudPanel.qml`
- Modify: `CMakeLists.txt`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write a failing module-state test**

Require `READY`, `LOCK`, `remainingMs`, and `CyberProgressBar` in the new component source.

- [ ] **Step 2: Implement `SkillModuleRow.qml`**

Each 54 px row contains:

- A 32 px keycap (`SPACE`, `E`, or passive rune).
- Live module name.
- `READY`, `LOCK`, or remaining time such as `0.8s`.
- A thin bar using the talent-specific cyan/indigo accent.
- Locked state: 44% opacity with a small crossed circuit line.
- Ready transition: one silver sweep and 180 ms border pulse; no permanent aggressive blinking.

- [ ] **Step 3: Implement `CombatModulesPanel.qml`**

Compose exactly three rows: dash, explosion, retribution. Do not repeat passive lifesteal/poison values here; those belong in the talent matrix.

- [ ] **Step 4: Anchor it in `HudPanel.qml`**

Place at top-right, width 292, top margin 112. Ensure it remains input-transparent so movement clicks/keys are unaffected.

- [ ] **Step 5: Build and verify 0%, mid-cooldown, ready, and locked states**

Expected: no native controls and no text overflow at 960×640 or maximised window size.

---

### Task 5: Add the talent matrix

**Files:**
- Create: `src/view/components/TalentNode.qml`
- Create: `src/view/components/TalentMatrix.qml`
- Modify: `src/view/components/HudPanel.qml`
- Modify: `CMakeLists.txt`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write failing source and data contract tests**

Require `LV.`, `LOCK`, `divine`, `chargeRatio`, and a five-row repeater in the QML source; verify the controller snapshot provides exactly five talents.

- [ ] **Step 2: Implement `TalentNode.qml`**

Render each talent as a compact 26 px horizontal row: 20 px rune, name, continuous charge rail, and either `LOCK` or `LV.` plus a two-digit rank. Derive charge inside the current five-rank tier:

```qml
readonly property int tierProgress: rank <= 0 ? 0 : ((rank - 1) % 5) + 1
readonly property int tier: rank <= 0 ? 0 : Math.floor((rank - 1) / 5) + 1
readonly property real chargeRatio: tierProgress / 5.0
readonly property bool divine: evolved
```

Fill the charge rail continuously from 0 to `chargeRatio` in cyan. Locked rows stay dark and empty. Evolved rows keep the original skill name supplied by the snapshot, then use a silver-to-muted-gold fill, a thin silver-gold double edge, and a small gold `DIVINE` tag. Do not add particles, animated halos, or pulsing text.

- [ ] **Step 3: Implement `TalentMatrix.qml`**

Use `CyberPanel` and five vertically stacked rows bound to `skillStatus.talents`. Add a quiet caption `CARD CHARGE // APPLIED`; do not show `playerTokens`.

- [ ] **Step 4: Anchor below combat modules**

Width 292, height 174, right margin 12, top margin 302. Keep a 10 px visual gap from the module panel.

- [ ] **Step 5: Verify locked, multi-rank, rank-over-five, and evolution states**

Expected: exact rank remains legible, every charge rail has identical width, and divine styling remains restrained.

---

### Task 6: Rebuild the Boss health bar

**Files:**
- Modify: `src/view/components/BossHealthBar.qml`
- Modify: `src/view/Main.qml`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: Write a failing Boss HUD source test**

Require `CyberProgressBar`, `boss.level`, `damageTailValue`, and `areaWindupRemainingMs` in the component source.

- [ ] **Step 2: Replace the 34 px prototype rectangle**

Build a 520×50 armour frame positioned below the central score and time:

- Header line: `THREAT`, Chinese Boss name, `LV.50` or `LV.100`.
- Main 14 px health bar: violet-to-magenta fill and a silver 380 ms damage tail.
- Keep exact HP inside the bar on the right and area-attack state on the left to avoid a decorative third row.
- During `areaWindupRemainingMs > 0`, show `AREA STRIKE` and pulse the bottom warning rail magenta for the real remaining windup only.
- Under 20% HP, add a slow 700 ms frame pulse; never flash the whole screen.

- [ ] **Step 3: Keep responsive top-centre anchoring**

Set `width: Math.min(520, parent.width - 360)` with a minimum of 360. Anchor it at top margin 54, below `TopRunStatus`. Side HUD panels begin at margin 112, preventing overlap with the central stack.

- [ ] **Step 4: Build and test Boss absence, level-50, level-100, hit-tail, windup, and low-HP states**

Expected: hidden when no Boss exists; no stale health remains after death.

---

### Task 7: Full visual QA and release update

**Files:**
- Modify only if QA finds defects in the components above.
- Update: `dist/MapWar-menu-victory-release-win64/MapWar.exe`

- [ ] **Step 1: Run the full Release build and tests**

```powershell
cmd.exe /d /s /c 'call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul && "C:\Qt\Tools\CMake_64\bin\cmake.exe" --build "D:\Projects\MapWar\build-release" --config Release'
C:\Qt\Tools\CMake_64\bin\ctest.exe --test-dir build-release -C Release --output-on-failure
```

Expected: 5/5 test executables pass.

- [ ] **Step 2: Capture the required visual states**

Capture at 960×640 and a maximised 2048×1152 window:

1. All skills locked, no Boss.
2. Mixed talent ranks with one evolved node.
3. Dash/explosion mid-cooldown and retribution ready.
4. Boss at full HP.
5. Boss hit with visible trailing damage.
6. Boss area-attack windup.
7. Boss below 20% HP.

- [ ] **Step 3: Review against the acceptance checklist**

- No camera or facing diagnostics.
- No panel overlaps at either window size.
- Map remains visible through panels.
- HP, EXP, cooldown, and Boss bars share the same armour language.
- Ready/locked/cooldown states differ by text and shape, not colour alone.
- Talent rank, charge, and divine evolution are never conflated.
- No native Qt progress styling remains.

- [ ] **Step 4: Replace the packaged executable and verify hashes**

```powershell
Copy-Item build-release\MapWar.exe dist\MapWar-menu-victory-release-win64\MapWar.exe -Force
Get-FileHash build-release\MapWar.exe
Get-FileHash dist\MapWar-menu-victory-release-win64\MapWar.exe
```

Expected: SHA-256 hashes match.

- [ ] **Step 5: Smoke-test the packaged executable**

Launch from the distribution directory, verify the menu and combat HUD render, then exit cleanly.

---

## Self-review result

- Spec coverage: camera/facing removal, central score/time/Boss hierarchy, talent charge bars, divine renaming, cooldown bars, and all other progress bars are each assigned to a task.
- Data integrity: talent ranks come from real card-applied state; dormant token currency is deliberately excluded.
- Type consistency: `skillStatus.talents` is a `QVariantList` of maps and Boss timing fields use integer milliseconds throughout C++ and QML.
- Scope control: no gameplay balance, input behaviour, map rendering, or character art changes are included.
