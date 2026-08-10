# MapWar 源码注释实施计划

> **给自动化执行者：** 使用 executing-plans 技能逐项执行本计划。

**目标：** 为 `src` 下所有可读源码添加中文、面向架构的注释，并说明项目代码结构。

**架构：** 保留现有 Qt 6/C++17 的模型-控制器-视图分层。在文件边界和关键状态转换处补充注释，重点解释地图/敌人生成、战斗时序、技能成长、事件快照和 QML 表现绑定。二进制资源不做修改。

**技术栈：** C++17、Qt 6 Core/Quick/Qml、QML、JavaScript、CMake、Qt Test。

---

### 任务 1：模型层

**文件：** `src/model/core/*`、`src/model/combat/*`、`src/model/progression/*`、`src/model/ai/*`、`src/model/world/*`

- [x] 添加文件/类导读，说明所有权、数据流和公开不变量。
- [x] 在移动碰撞、战斗计时、状态效果、AI 决策、Boss 阶段、升级选择和 `GameWorld::tick` 处添加关键流程说明。
- [x] 保持行为不变，保留工作区中原有用户修改。

### 任务 2：控制器层和入口

**文件：** `src/main.cpp`、`src/controller/GameController.*`、`src/controller/SnapshotMapper.*`

- [x] 解释 QML 桥接、属性通知约定、操作转发、排行榜持久化和 QVariant 快照结构。
- [x] 解释确定性地图种子和原型世界初始化。

### 任务 3：视图层

**文件：** `src/view/Main.qml`、`src/view/GameScene.qml`、`src/view/BattleArt.js`、`src/view/components/*.qml`

- [x] 添加组件职责、控制器绑定、定时器、事件时序和可复用视觉组件说明。
- [x] 添加坐标转换、精灵动画、菜单状态、覆盖层、技能卡和 Boss 预警说明。
- [x] 将源码中原有英文注释翻译为中文。

### 任务 4：验证和结构文档

**文件：** `docs/source-structure.md`

- [x] 编写源码树和运行时数据流说明。
- [x] 运行工作区现有 CMake 构建，成功生成主程序和 5 个测试程序。
- [ ] CTest 中 `MapWarSkillTests`、`MapWarBossTests`、`MapWarControllerTests` 通过；`MapWarWorldTests` 和 `MapWarProgressionTests` 在测试启动阶段发生既有的 Windows 访问冲突，需要单独排查。
- [x] 检查每个 `.cpp`、`.h`、`.qml`、`.js` 文件都有文件级导读。
- [ ] 运行 `git diff --check`，确认无空白错误并检查改动范围。
