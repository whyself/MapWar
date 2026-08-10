# MapWar

MapWar 是一个使用 Qt 6、C++17 和 QML 开发的俯视角网格战斗游戏原型。玩家在持续刷新的战场上移动、攻击、升级并选择技能卡牌，在 50 级和 100 级迎战从天而降的 Boss。

当前版本集中验证战斗循环、技能成长、Boss 战、原生序列帧动画以及 C++ 模型与 QML 表现层之间的边界。

![MapWar start menu](src/view/assets/menu/start-menu-poster-ice-sea-soda-v1.png)

## 当前功能

- 基于网格的玩家、普通敌人、精英敌人、转生友军和 Boss 行为。
- 普通攻击、冲刺、爆炸、毒素、反击和吸血等战斗机制。
- 普通升级卡、技能解锁卡和进化卡抽取流程。
- 50 级与 100 级 Boss：入场坠落、地面伤害、石头破坏、单位击退和阵地攻击。
- 经验倍率、玩家造成伤害倍率和开局抽卡次数设置。
- 开始菜单、暂停、失败、胜利结算和本地前三名记录。
- 四方向角色序列帧、紫色中毒状态、石头破碎及 Boss 入场动画。
- 当前版本不包含背景音乐、配音或游戏音效。

## 操作

| 操作 | 按键 |
| --- | --- |
| 移动或攻击相邻目标 | `W/A/S/D` 或方向键 |
| 冲刺 | 按住 `Space`，再按方向键；也支持先按住方向再按 `Space` |
| 选择卡牌 | 鼠标点击或界面对应数字键 |

冲刺必须由空格和方向键组合触发，单独按空格不会自动向当前朝向冲刺。

## 技术结构

```text
src/
|- main.cpp               Qt 应用入口
|- controller/            QML 接口、快照映射和存档
|- model/
|  |- core/               地图、坐标和单位基础数据
|  |- combat/             单次攻击结算
|  |- progression/        技能、卡池和数值配置
|  |- ai/                 敌人、友军和 Boss 决策
|  `- world/              权威游戏状态与模拟循环
`- view/                  QML 界面、场景、组件和运行时资产

tests/                    C++ 模型/控制器测试和 Python 资产测试
tools/art/                序列帧与预览生成脚本
docs/                     数值、架构、资产和实现记录
```

C++ 层维护全部权威状态，QML 只负责输入和显示。`GameController` 接收界面操作，`GameWorld` 推进模拟，`SnapshotMapper` 将状态转换为 QML 可消费的快照。

更详细的说明见 [源码结构](docs/source-structure.md)、[数值与规则](docs/game-balance.md) 和 [美术资产说明](docs/art-assets.md)。

## 环境要求

- Windows 10/11 x64
- CMake 3.21 或更高版本
- Ninja
- Visual Studio 2022 Build Tools，包含 MSVC x64 工具链
- Qt 6.11 MSVC 2022 x64，至少包含 Core、Quick、Qml 和 Test
- Python 3.11 或更高版本；资产测试需要 Pillow

下面的命令假设 Qt 安装在 `C:\Qt\6.11.0\msvc2022_64`。

## 编译

在 PowerShell 中执行：

```powershell
Set-Location 'D:\Projects\MapWar'

$vsDev = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$buildCommand = 'call "' + $vsDev + '" && cmake -S . -B build-final -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:\Qt\6.11.0\msvc2022_64 && cmake --build build-final --parallel 2'

cmd.exe /d /c $buildCommand
if ($LASTEXITCODE -ne 0) { throw "Build failed: $LASTEXITCODE" }
```

编译结果位于 `build-final/MapWar.exe`。

## 测试

```powershell
python -m unittest discover -s tests -q

$vsDev = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'
$testCommand = 'call "' + $vsDev + '" && ctest --test-dir build-final --output-on-failure -C Release'
cmd.exe /d /c $testCommand
```

当前基线包含 26 个 Python 测试和 5 个 Qt/C++ 测试目标。

## 生成 Windows 发行包

先完成 Release 编译，再执行：

```powershell
$projectDir = 'D:\Projects\MapWar'
$buildDir = Join-Path $projectDir 'build-final'
$packageDir = Join-Path $projectDir 'dist\MapWar-final-win64'
$qtDir = 'C:\Qt\6.11.0\msvc2022_64'
$vsDev = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat'

New-Item -ItemType Directory -Path $packageDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $buildDir 'MapWar.exe') -Destination $packageDir -Force

$deployCommand = 'call "' + $vsDev + '" && "' + $qtDir + '\bin\windeployqt.exe" --release --qmldir "' + $projectDir + '\src\view" --dir "' + $packageDir + '" "' + $buildDir + '\MapWar.exe"'
cmd.exe /d /c $deployCommand
if ($LASTEXITCODE -ne 0) { throw "Deploy failed: $LASTEXITCODE" }

Compress-Archive -Path $packageDir -DestinationPath (Join-Path $projectDir 'dist\MapWar-final-win64.zip') -Force
```

`build-final/`、`dist/`、`output/`、本地生成参考和下载的原始素材不会进入 Git 仓库。

## 项目状态

这是仍在迭代的游戏原型。规则与表现资产已经具备自动测试，但正式发布前仍需要持续进行长时间战斗、不同缩放比例和低性能设备上的人工验证。
