# MapWar 源码结构

MapWar 是一个 Qt 6/C++17 与 QML 组合的俯视角网格战斗游戏。运行时数据只在 C++ 模型层维护，QML 负责显示和输入，二者通过 `GameController` 和 `SnapshotMapper` 连接。

## 目录职责

```text
src/
├─ main.cpp                         Qt 应用入口，创建 QML 引擎和控制器
├─ controller/
│  ├─ GameController.*              QML 可见属性、玩家操作、存档和新局生命周期
│  └─ SnapshotMapper.*              C++ 对象到 QVariantList/QVariantMap 的表现层快照
├─ model/
│  ├─ core/                         Point、Direction、TileMap、Unit 等基础数据
│  ├─ combat/                       一次攻击的伤害计算和结果
│  ├─ progression/                  平衡常量、技能卡池和技能状态变更
│  ├─ ai/                           敌人、盟友、Boss 的决策/几何辅助
│  └─ world/                        GameWorld 权威状态与完整模拟循环
└─ view/
   ├─ Main.qml                      顶层窗口、菜单/游戏状态、快照轮询和事件消费
   ├─ GameScene.qml                 地图、单位、特效和 Canvas 坐标转换
   ├─ BattleArt.js                  精灵和战斗特效的确定性绘制函数
   └─ components/                   HUD、菜单、技能卡、弹窗和样式化控件
```

`src/view/assets/` 中的 PNG/GIF/字体是 Qt 资源，不是源码，因此没有添加注释。

## 一帧游戏如何流动

1. `Main.qml` 中的定时器调用 `gameController.update(deltaMs)`。
2. `GameController` 把时间交给 `GameWorld::tick`。
3. `GameWorld` 依次推进玩家状态、冷却、炸弹/毒素、盟友 AI、Boss AI、敌人 AI、死亡清理和刷怪；攻击、升级和胜利会生成带递增序号的事件。
4. `stateChanged` 通知 QML；QML 再通过 `SnapshotMapper` 读取地块、单位、技能、Boss 和事件快照。
5. `Main.qml` 按事件序号只消费新事件，更新动画对象并请求 `GameScene` 重绘；组件从属性快照渲染 HUD 和覆盖层。

## 重要边界

- `TileMap` 只负责地形；单位占用索引在 `GameWorld::rebuildOccupancy` 中维护。
- `CombatSystem` 只计算一次攻击，不负责经验、分数、吸血或死亡；这些副作用由 `GameWorld` 统一处理。
- AI 系统返回下一步或攻击意图，不直接修改世界，便于单元测试。
- `SnapshotMapper` 是 C++/QML 的数据契约。修改快照字段时，需要同步检查 `Main.qml`、`GameScene.qml` 和相关组件。
- `BalanceConfig.h` 是数值平衡的集中入口，玩法代码应优先引用其中的常量或函数。
