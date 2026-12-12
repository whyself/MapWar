> 经典版历史记录。月蚀行者版请参阅 [源码结构](source-structure.md) 和 [新版美术记录](eclipse-art.md)。

# MapWar `src` 代码结构介绍

## 目录结构

```text
src/
├─ main.cpp
├─ controller/          控制层
│  ├─ GameController.h/.cpp
│  └─ SnapshotMapper.h/.cpp
├─ model/               模型层
│  ├─ core/             基础数据
│  ├─ combat/           战斗系统
│  ├─ progression/      成长与技能系统
│  ├─ ai/               AI 系统
│  └─ world/            游戏世界
└─ view/                视图层
   ├─ Main.qml
   ├─ GameScene.qml
   ├─ BattleArt.js
   ├─ components/
   └─ assets/
```

## 各文件组职责

### 程序入口

- `main.cpp`：创建 Qt 应用、游戏控制器和 QML 引擎，并把 `GameController` 提供给 QML 使用。

### Controller 控制层

- `GameController.h/.cpp`：连接 QML 和游戏模型。接收移动、冲刺、爆炸、选卡等操作，调用 `GameWorld`，并向界面提供血量、等级、分数等状态。
- `SnapshotMapper.h/.cpp`：把 C++ 中的地图、单位、技能和战斗事件转换成 QML 可以直接读取的数据。

### Model 模型层

#### `model/core`

- `Point.h`：定义地图坐标。
- `Direction.h`：定义上下左右四个方向。
- `TileMap.h/.cpp`：管理地图大小、地面、石块和通行判断。
- `Unit.h/.cpp`：定义并创建玩家、敌人、友军和 Boss，保存生命值、攻击力、位置和冷却等属性。

#### `model/combat`

- `CombatSystem.h/.cpp`：负责一次攻击的伤害计算，并判断目标是否死亡。

#### `model/progression`

- `BalanceConfig.h`：集中保存角色、敌人、Boss、技能和升级的数值参数。
- `SkillSystem.h/.cpp`：管理技能卡、技能解锁、技能强化和技能进化。

#### `model/ai`

- `EnemyAiSystem.h/.cpp`：控制普通敌人向玩家靠近。
- `AllyAiSystem.h/.cpp`：控制友军寻找并攻击敌人。
- `BossSystem.h/.cpp`：计算 Boss 的占用范围和范围攻击区域。

#### `model/world`

- `GameWorld.h/.cpp`：整个游戏的核心，统一管理地图、单位、移动、碰撞、战斗、经验、技能、AI、Boss、刷怪、死亡和胜利。`tick()` 是主要更新入口。

### View 视图层

- `Main.qml`：管理菜单、游戏、暂停、死亡和胜利等界面，并定时更新游戏。
- `GameScene.qml`：处理键盘输入，绘制地图、角色和战斗特效。
- `BattleArt.js`：提供角色动画和特效的绘制方法。
- `components/`：存放 HUD、菜单、技能卡、Boss 血条和弹窗等界面组件。
- `assets/`：存放角色、地图、特效、菜单图片和字体资源。

## 架构总结

项目采用 MVC 思路：QML 视图负责输入和显示，`GameController` 负责连接两层，`GameWorld` 负责处理所有游戏规则和状态。这样可以将界面表现与游戏逻辑分开，方便修改和扩展。
