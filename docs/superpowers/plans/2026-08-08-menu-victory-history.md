# 主菜单、胜利结算与历史战绩 Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** 为 MapWar 增加可重新开局的主菜单、0.1～10.0 倍经验设置、媒体设置、最终 Boss 胜利结算，以及持久化的历史 Top 3 战绩。

**Architecture:** `GameWorld` 负责经验倍率、游戏计时和最终 Boss 胜利状态；`GameController` 负责新开局和使用 `QSettings` 保存 Top 3；QML 只负责菜单、历史页、胜利页和音量控件。胜利条件统一为击败最大生命 50000 的 100 级最终 Boss，所有击杀来源共用同一 Boss 死亡处理函数。

**Tech Stack:** C++17、Qt 6 Core/QML/Quick、QSettings、Qt Test、QML Controls。

---

### Task 1: 模型层经验倍率、计时与胜利状态

**Files:**
- Modify: `src/model/world/GameWorld.h`
- Modify: `src/model/world/GameWorld.cpp`
- Test: `tests/model/tst_progression.cpp`
- Test: `tests/model/tst_boss.cpp`

- [ ] **Step 1: 写经验倍率累计测试**

在 progression 测试中创建 `GameWorld`，设置 `0.1` 倍倍率，连续奖励 10 次 1 点经验，验证最终得到 1 点经验；再验证倍率被限制到 `0.1～10.0`。

- [ ] **Step 2: 写最终 Boss 多来源胜利测试**

分别通过普通攻击测试入口和毒伤杀死 `BalanceConfig::level100BossHp` Boss，验证 `isVictory()` 为真；杀死 50 级 Boss 时保持为假。

- [ ] **Step 3: 实现模型状态**

新增：

```cpp
void setExperienceMultiplier(double multiplier);
double experienceMultiplier() const;
bool isVictory() const;
int elapsedMs() const;
```

`awardExperience()` 使用小数余数累计倍率后的经验；`tick()` 仅在未胜利时累计时长并推进世界。新增 `handleBossDeath(const Unit &boss)`，普通攻击、冲刺、爆炸、毒伤和反击均通过它设置最终胜利状态。

- [ ] **Step 4: 运行模型测试**

Run: `ctest --test-dir build-release -C Release -R "MapWarProgressionTests|MapWarBossTests" --output-on-failure`

Expected: 两组测试通过。

### Task 2: 控制器新开局与 Top 3 持久化

**Files:**
- Modify: `src/controller/GameController.h`
- Modify: `src/controller/GameController.cpp`
- Test: `tests/controller/tst_gamecontroller.cpp`

- [ ] **Step 1: 写控制器契约测试**

验证 QML 可访问以下接口：

```cpp
Q_PROPERTY(bool victory READ victory NOTIFY stateChanged)
Q_PROPERTY(double experienceMultiplier READ experienceMultiplier NOTIFY stateChanged)
Q_PROPERTY(int elapsedMs READ elapsedMs NOTIFY stateChanged)
Q_INVOKABLE void startNewGame(double experienceMultiplier);
Q_INVOKABLE QVariantList topScores() const;
```

- [ ] **Step 2: 写重新开局测试**

先改变当前世界，再调用 `startNewGame(2.5)`；验证等级、分数、死亡次数、胜利状态和地图均被重置，经验倍率为 2.5。

- [ ] **Step 3: 实现 Top 3 保存**

控制器第一次观察到 `world.isVictory()` 时记录一次结算。记录字段为 `completedAt`（本地日期时间）、`experienceMultiplier`、`score`、`clearTimeMs`。使用 `QSettings` 数组存储，按分数降序、同分用时升序排序，只保留前三条；同一局通过布尔锁避免重复写入。

- [ ] **Step 4: 运行控制器测试**

Run: `ctest --test-dir build-release -C Release -R MapWarControllerTests --output-on-failure`

Expected: 测试通过。

### Task 3: 简单主菜单与历史战绩页

**Files:**
- Create: `src/view/components/StartMenu.qml`
- Modify: `src/view/Main.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: 创建主菜单基础布局**

用 `Column`、`GroupBox`、`Slider`、`CheckBox` 和 `Button` 完成三个区域：开始游戏、难度设置、媒体设置。经验倍率 Slider 范围 `0.1～10.0`、步长 `0.1`；媒体包含背景音乐音量、游戏音效音量和总静音。

- [ ] **Step 2: 创建历史页**

在同一组件内使用状态切换显示独立历史页，列出 Top 3 的名次、完成时间、经验倍率、最终得分和格式化通关时间；无记录时显示说明和返回按钮。

- [ ] **Step 3: 接入游戏流程**

`Main.qml` 增加 `screenState`，启动时为 `menu`。开始按钮调用 `gameController.startNewGame(experienceMultiplier)`，清空视图动画缓存后进入 `playing`；只有 `playing` 状态才推进 Timer 和接受游戏快捷键。

- [ ] **Step 4: 编译检查 QML**

Run: `cmake --build build-release --config Release --parallel`

Expected: QML 缓存编译成功。

### Task 4: 胜利结算与返回主菜单

**Files:**
- Create: `src/view/components/VictoryOverlay.qml`
- Modify: `src/view/Main.qml`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: 创建胜利结算基础布局**

显示“作战胜利”、最终得分、完成日期时间、经验倍率、通关用时和死亡次数，提供“返回主菜单”和“使用当前设置再来一局”两个按钮。

- [ ] **Step 2: 接入胜利状态**

Timer 检测 `gameController.victory` 后停止推进并切换 `screenState = "victory"`；返回主菜单刷新 Top 3，再来一局复用当前经验与媒体设置。

- [ ] **Step 3: 更新数值文档**

在 `docs/game-balance.md` 记录经验倍率范围、胜利条件、计时范围和 Top 3 排序规则。

- [ ] **Step 4: 全量验证**

Run: `ctest --test-dir build-release -C Release --output-on-failure`

Expected: 5/5 测试通过；部署后的 Release 可持续启动至少 5 秒。
