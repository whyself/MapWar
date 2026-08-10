# Ice Sea Soda Start Menu Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Restyle the MapWar start menu around the approved Ice Sea Soda poster, then rebuild and refresh the Win64 release package.

**Architecture:** Keep the existing menu state and controller signals unchanged. Add reusable QML controls for poster-derived buttons, panels, and sliders; consume them from `StartMenu.qml`; register them and the existing poster in the QML resource module. Package by building `build-release`, copying the executable and QML assets through CMake/Qt deployment, and smoke-launching the packaged executable.

**Tech Stack:** C++17, Qt 6 Quick/QML, CMake/Ninja, Windows `windeployqt`.

---

### Task 1: Add reusable Ice Sea Soda menu controls

**Files:**
- Create: `src/view/components/FrostMenuButton.qml`
- Create: `src/view/components/FrostGroupBox.qml`
- Create: `src/view/components/FrostSlider.qml`
- Create: `src/view/components/MetalText.qml`
- Create: `tools/art/generate_menu_title.py`
- Create: `src/view/assets/fonts/NotoSansSC-VF.ttf`
- Create: `src/view/assets/menu/menu-title-metallic-silver-v1.png`
- Create: `src/view/assets/menu/labels/menu-label-start-v1.png`
- Create: `src/view/assets/menu/labels/menu-label-difficulty-v1.png`
- Create: `src/view/assets/menu/labels/menu-label-media-v1.png`
- Create: `src/view/assets/menu/labels/menu-label-exit-v1.png`
- Create: `src/view/assets/menu/labels/menu-label-back-v1.png`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Implement the menu button**

Create a `Button` with `primary`, `trailingText`, `fontFamily`, and `labelSource` properties. When `labelSource` is set, render the transparent metallic label image while retaining `Button.text` as the semantic label. Use `#101B29` for the dark surface, `#EAF4FA` for text, and `#5FE5FF` for focus/primary accents. Give pressed, hovered, disabled, and keyboard-focus states distinct colors without changing geometry.

- [ ] **Step 2: Implement the panel and slider**

Create a poster-matched `GroupBox` with a translucent navy background and cyan title divider. Create a `Slider` with a dark track, cyan progress fill, and ice-white circular handle. Add `MetalText`, which masks a vertical ice-white/steel-blue gradient with live Noto Sans SC text and places it over a dark armor-like outline.

- [ ] **Step 3: Register the controls**

Bundle Noto Sans SC Variable for consistent live Chinese glyphs. Generate a transparent 1200×280 title image and five transparent high-resolution button label images from Noto Sans SC and Bahnschrift. Use an ice-white-to-steel vertical fill, dark navy outer stroke, silver inner stroke, and restrained cyan glow. Register the font, typography PNG set, and all reusable controls in `CMakeLists.txt` so deployed builds can resolve them from the QML resource module.

- [ ] **Step 4: Validate QML registration**

Run:

```powershell
cmake --build build-release --config Release
```

Expected: CMake regenerates the QML module and compiles without missing-component errors.

### Task 2: Restyle the start menu around the poster

**Files:**
- Modify: `src/view/components/StartMenu.qml`

- [ ] **Step 1: Define poster-derived visual tokens**

Add menu-level font and color properties. Use the generated metallic title image for the display heading and the generated metallic label images for static button captions. Retain each button's real `text` value for semantics. Use `Microsoft YaHei UI` for dynamic Chinese UI text, with `Noto Sans CJK SC` as the non-Windows fallback.

- [ ] **Step 2: Improve poster treatment**

Retain `start-menu-poster-ice-sea-soda-v1.png`, reduce the full-screen scrim, and add localized top/bottom gradients so the illustration remains visible while text stays readable.

- [ ] **Step 3: Apply reusable controls**

Replace start, difficulty, media, exit, and return buttons with `FrostMenuButton`. Replace menu `GroupBox` instances with `FrostGroupBox` and experience sliders with `FrostSlider`. Keep all existing signals and state transitions unchanged.

- [ ] **Step 4: Strengthen hierarchy and readability**

Use an ice-white `MAPWAR` display heading, cyan eyebrow/subtitle, 48px-or-larger targets, consistent 8px spacing, and blue-toned ranking rows. Ensure the main CTA is the only primary button.

- [ ] **Step 5: Run static checks**

Run:

```powershell
rg -n "Button \{|GroupBox \{|Slider \{" src/view/components/StartMenu.qml
```

Expected: menu actions and panels use the reusable Frost components; remaining native controls are only `SpinBox` and `CheckBox`.

### Task 3: Build, test, and refresh the release package

**Files:**
- Update generated build output: `build-release/MapWar.exe`
- Update package output: `dist/MapWar-menu-victory-release-win64/`

- [ ] **Step 1: Build Release**

Run:

```powershell
cmake --build build-release --config Release
```

Expected: build succeeds and `build-release/MapWar.exe` has a new timestamp.

- [ ] **Step 2: Run automated tests**

Run:

```powershell
ctest --test-dir build-release -C Release --output-on-failure
```

Expected: all registered model/controller tests pass.

- [ ] **Step 3: Refresh the package**

Copy the new executable to `dist/MapWar-menu-victory-release-win64/MapWar.exe`, then run the Qt 6 `windeployqt` executable discovered from the build cache against the packaged executable with QML directory `src/view`.

- [ ] **Step 4: Smoke-launch the packaged game**

Start the packaged executable hidden or minimized, wait for the process to initialize, confirm it stays alive without new QML errors, then close only that verified process.

- [ ] **Step 5: Verify package freshness**

Compare SHA-256 hashes and timestamps for `build-release/MapWar.exe` and the packaged executable. Expected: hashes match and the packaged timestamp is current.
