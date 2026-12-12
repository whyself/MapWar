# 月蚀行者源码结构

| 位置 | 职责 |
| --- | --- |
| `src/main.cpp` | 注册战场控件、控制器和声音对象，启动 Qt Quick 窗口 |
| `src/model` | 地图占位、对战、刷怪、AI、技能池、升级、连斩和胜负 |
| `src/controller` | 输入接口、战绩持久化、卡牌前后数值与首领信息 |
| `src/view/Main.qml` | 窗口、键盘、设置、每帧推进、界面切换和音量混合 |
| `src/view/eclipse` | 菜单、选卡、战斗状态栏、暂停和结算 |
| `src/view/BattleField.*` | 从只读世界抓取单位状态，处理表现事件，绘制战场、落点和特效 |
| `src/view/Actors.*` | 用局部坐标绘制白狐、面鬼、精英、友军、首领及障碍物 |
| `src/audio/Audio.*` | 分层配乐、事件音效、离线合成与 Windows 音频输出 |
| `tools/capture.cpp` | 可选演示工具，使用独立配置和脚本按键，快进两段等级，输出含游戏混音的视频 |
| `tools/package.ps1` | 部署 Qt 依赖、运行库和操作说明，压缩 Windows 发行包 |

## 单帧流程

`FrameAnimation` 只在战斗时推进模拟。菜单、选卡、暂停、等待复生和结算期间停表。窗口失焦时清空按键并暂停战斗。模拟按实际帧间隔推进，单帧上限 66 毫秒。

`BattleField::sync` 在界面线程读取控制器提供的只读世界，更新上一帧位置、朝向和事件序号。`paint` 使用已同步的绘制数据。石庭按世界坐标镜像平铺，运动单独插值。闪避、预警和伤害均由模型格坐标决定。血条、卡牌、评分通过控制器和 `SnapshotMapper` 提供给 QML。

`Audio` 用原子变量传递场景、音量和触发事件。合成器以 44.1 kHz 生成双声道 PCM。主菜单使用拨弦与钟音，战斗加入打击乐，首领场景提高速度。Windows 输出使用 WinMM 并在独立线程中填充缓冲。无音频设备时仍可游玩。

`MapWarCore` 与 `MapWarPresentation` 是两个共享源码的静态库。经典版 QML 和绘制脚本移至 `archive/classic/view`，旧贴图保留供素材工具测试。新版打包资源由 `CMakeLists.txt` 明确列举。

## 2.0 变化

`src/model/world/Draft.cpp` 维护卡池、补修、进化机会、月契与重抽。`src/model/progression/Night.h` 记录该局资源、限时目标和效果事件。`src/model/world/Night.cpp` 处理移动之外的近战、月落、环斩、施法、祭坛和拾取，统一使用模拟时间。`GameController::startRun` 负责新种子、同种子和练习模式。当前为本地单人游戏，同种子重试用于复现地图和发牌。没有实现网络同步。

`BattleField` 缓存石庭、单位动画帧、光晕和浮字，重建地形时只覆盖视口及周边。流畅优先只调整战场像素，画质设置可锁回原生分辨率。`tests/model/tst_night.cpp` 覆盖单项机制，`tests/model/tst_run.cpp` 走完整对局，`tests/view/tst_view.cpp` 使用真实窗口、输入事件与独立战绩存储验证界面。
