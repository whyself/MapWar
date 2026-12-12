# 月蚀行者 3.0 · 裂境

一只白狐，三种流派，九关连战。用冲刺穿过敌群，把妖怪引到一起引爆，等首领破势时开启月蚀。

[快速开始](#快速开始) · [构建与验证](#构建与验证) · [玩法与平衡测试](docs/rift-release.md)

![三种流派](src/view/assets/eclipse/paths.png)

仓库提供游戏源码和素材。按下方步骤构建并打包后，可直接运行 `dist/MapWar-Rift-win64/MapWar.exe`。分发时使用生成的 `dist/MapWar-Rift-win64.zip`，完整解压后启动。第二版和第三版的战绩分开记录。

## 快速开始

按 Enter 进入流派页。上下键切换难度，按数字键选定流派并立即出发。听风适合熟悉技能，破阵是默认难度，修罗会提高敌方血量、移速、伤害和部分咒阵频率。

| 按键 | 动作 | 第 3 或第 6 关可选的流派觉醒 |
| --- | --- | --- |
| 1 绯刃 | 近战扫击，第三击环斩 | 双月回斩追加背向判定，第三击可双重命中 |
| 2 流星 | 三发穿透齐射 | 五星追魂每次发射五枚，飞行中追踪目标 |
| 3 狐焰 | 三枚狐火绕身，间歇震荡 | 六道狐焰将环身火焰增加到六枚，逐枚检查碰撞 |

**WASD / 方向键** 八向移动，进入攻击范围后自动出招。**空格** 冲刺闪避，**E** 原地聚怪引爆，**Q** 满月能时清弹并爆发。进入青圈能点亮阵眼，离开不会清空进度。冲刺穿过首领、聚爆和完美闪避都能积累破势。红色预警填满时结算，破势期间首领承受双倍伤害。

击杀自动升阶。普通关结束回复 10 点生命，首领关回复 25 点。前七关可在选择最后一项奖励前按 F 立险契，放弃这次回血，让下一关更难，赢取一次额外强化。按 R 重抽普通奖励，Esc 暂停查看当前搭配，M 静音，F11 全屏。

[操作说明](docs/play.txt) · [第三版规则与模拟结果](docs/rift-release.md) · [美术记录](docs/rift-art.md) · [第二版记录](docs/night-release.md)

## 构建与验证

在 Windows x64 的 Visual Studio 2022 x64 Native Tools 命令行中执行。需要 CMake、Ninja、Qt 6.8.3 MSVC x64 的 Core、Quick、QML、Quick Controls 和 Test。可按本机位置修改 `QTROOT`。

```bat
set "QTROOT=%CD%\output\eclipse\sdk\6.8.3\msvc2022_64"
set "PATH=%QTROOT%\bin;%PATH%"
cmake -S . -B build-rift -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QTROOT%" -DMAPWAR_BUILD_PREVIEW=ON
cmake --build build-rift --parallel 6
ctest --test-dir build-rift --output-on-failure --timeout 120
build-rift\RiftBenchmark.exe 30 > balance.csv
pwsh -NoProfile -File tools\package.ps1 -QtRoot "%QTROOT%" -BuildDir build-rift
```

`MAPWAR_BUILD_PREVIEW` 可选，开启后会额外编译模拟器和录制工具。确保 PATH 内有 FFmpeg，设置 `QT_QPA_FONTDIR=C:/Windows/Fonts`，在目标输出目录运行 `MapWarPreview.exe` 生成 MP4。加参数 `stills` 可导出固定帧。素材工具测试使用 `python -m unittest discover -s tests -q`，需要 Pillow。

`src/rift` 包含第三版模型、战斗、敌人、场景与程序入口。`src/view/rift` 包含菜单、战斗界面、流派及奖励。`tests/rift` 包含第三版窗口和机制测试以及用于模拟的策略。保留了之前各版的测试和素材。
