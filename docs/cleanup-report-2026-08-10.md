# MapWar 清理报告

日期：2026-08-10

## 清理范围

- 删除 `src/view/BattleArt.js` 中不再被 QML 调用的 `drawManhattanDetonation`
  和 `drawZigzag` 包装函数，保留当前使用的固定成本
  `drawManhattanDetonationBatch` 及其 `appendZigzag` 几何辅助函数。
- 从 Qt 资源包移除角色主图
  `hero-directional-master-v1.png` 和 `slime-action-master-v1.png`。
  两张图仍保留在源码目录作为制作参考，不再被打进最终程序。
- 删除 18 个已被当前版本替代的运行时素材：旧版主角攻击/冲刺图、旧版重生史莱姆
  图、敌人旧预览图、旧纵向图、回滚后的蓝色炸弹运行时图，以及两张旧地图图集。
- 删除只生成上述回滚蓝色炸弹、且没有任何运行时调用的
  `tools/art/build_blue_flash_bomb_asset.py`。
- 清理 `output/animation-previews/` 中 29 个旧 GIF、接触表 PNG、临时帧和 4x4 Boss
  预览，仅保留当前脚本生成的 17 个评审 GIF。
- 删除根目录和正式包目录中的测试日志，并删除已被正式程序替代的
  `MapWar-update.exe` 副本。

## 保留策略

仍被 QML、CMake、测试或素材生成脚本使用的文件未删除，包括当前四方向角色图、
中毒紫色图、3x3 Boss/两种石头动画、闪光弹原始物体条，以及透明炸弹源图。
角色主图、参考包和生成输入也保留，后续仍可重新生成运行时图。

## 验证结果

- `python -m unittest discover -s tests -q`：26/26 通过。
- `ctest --test-dir build-final -C Release --output-on-failure`：5/5 通过。
- `python tools/art/build_animation_previews.py`：重新生成 17 个当前 GIF。
- Release 程序已覆盖到
  `dist/MapWar-menu-victory-release-win64/MapWar.exe`，文件大小 25,331,200 字节。
- SHA-256：
  `9DF89862508F876136031A450B6AFF83D4A973575AC98F17F040145946C47953`
- 正式包启动 6 秒冒烟：窗口标题 `MapWar`，`Responding=True`，窗口句柄有效。

构建目录未删除，以避免影响当前 Qt/CMake 调试流程；它们不进入最终分发包。
