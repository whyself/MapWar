# 月蚀行者 2.0 · 月契

进入月下石庭，控制白狐贴身攻击，借冲刺避开咒阵，选择秘术和月契。击败百级夜叉王即通关。

![月下石庭](../src/view/assets/eclipse/moon.png)

## 运行

Windows x64 直接打开 `dist/MapWar-Night-win64/MapWar.exe`。需要分享时复制 `dist/MapWar-Night-win64.zip`，完整解压后启动。25 秒带声预览 `dist/MapWar-Night.mp4` 使用脚本快进等级，以便同时展示前期选卡、月契、进化与双首领。上一版 `dist/MapWar-Lunar-win64` 保留。

| 操作 | 按键 |
| --- | --- |
| 移动、贴身攻击、与友军换位 | WASD / 方向键 |
| 原地连续攻击，第三击触发环斩 | 按住 J |
| 释放月落，清除小怪咒阵并短暂无敌 | 月能满后按 Q |
| 冲刺，命中前 0.28 秒可触发完美闪避 | 解锁后按空格和方向键 |
| 放置爆点，0.65 秒后引爆 | 解锁后按 E |
| 选择卡牌 | 1 / 2 / 3 或点击卡牌及下方数字 |
| 重抽普通或月契卡 | R |
| 放弃一次进化，换一次重抽 | 0 |
| 暂停、静音、全屏 | Esc、M、F11 |
| 暂停、倒下或结算时重玩同一种子 | T |
| 暂停、倒下或结算时回主菜单 | H |

每 5 级选卡。10、30、60 级获得进化机会。缺前置时可补修，保留进化机会至下一次普通选卡。15、35、55、75、95 级缔结月契，暂停时可查看本局搭配。每局初始两次重抽。拾取青色月魄回血充能，守住祭坛还会奖励重抽。

夜行模式可复生一次，第二次倒下结束本局。在行程设置里可切换无限复生的练习模式，练习成绩不入榜。上版的本地排行榜继续保留。

| 行程预设 | 经验 | 玩家伤害 | 开局选卡 |
| --- | --- | --- | --- |
| 踏青 | 7 倍 | 2.5 倍 | 3 次 |
| 夜行（默认） | 4 倍 | 1.6 倍 | 2 次 |
| 苦修 | 1 倍 | 1 倍 | 1 次 |

声音与画面中可以调整音乐、音效、减少动态效果和战场画质。默认流畅优先会根据帧耗时调整战场渲染分辨率。菜单、文字和卡牌保持原生分辨率。

## 构建、测试与打包

使用 Windows x64、Visual Studio 2022 x64 Native Tools 命令行、CMake、Ninja 和带 Core、Quick、QML、Quick Controls、Test 的 Qt 6.8.3 MSVC 2022 x64。在工程根目录执行以下命令。其他 Qt 安装位置请相应修改 `QTROOT`。

```bat
set "QTROOT=%CD%\output\eclipse\sdk\6.8.3\msvc2022_64"
set "PATH=%QTROOT%\bin;%PATH%"
cmake -S . -B build-lunar -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QTROOT%"
cmake --build build-lunar --parallel 6
ctest --test-dir build-lunar --output-on-failure
pwsh -NoProfile -File tools\package.ps1 -QtRoot "%QTROOT%" -BuildDir build-lunar
```

配置时增加 `-DMAPWAR_BUILD_PREVIEW=ON` 可编译 `MapWarPreview`。在单独的输出目录运行该工具会写入 `MapWar-Night.mp4`，需要 PATH 中有 FFmpeg。Windows 无窗口录制时设置 `QT_QPA_FONTDIR=C:/Windows/Fonts`，推荐使用 100% 缩放。

八个 CTest 目标覆盖世界、成长、技能、首领、控制器、离屏界面及音频、六局固定种子的完整通关、九种月契和新战斗机制。设置环境变量 `MAPWAR_CAPTURES` 为已存在的目录可导出界面测试的截图。旧素材工具的 26 项 Python 测试可运行 `python -m unittest discover -s tests -q`，需要 Pillow。

参阅 [2.0 验收](night-release.md)、[源码结构](source-structure.md)、[平衡参数](game-balance.md)、[美术生成记录](eclipse-art.md)。
