# 《月蚀行者 · 裂境》美术记录

第三版使用内置 imagegen 生成两张原创游戏素材。生成结果以 PNG 原样存放，程序负责分区裁切、缩放和叠加。战斗中的角色、技能、碰撞、预警和轨迹由 C++ 实时绘制。沿用的标题、主菜单及图标见 [前版美术记录](eclipse-art.md)。

## 三流派立绘

[paths.png](../src/view/assets/eclipse/paths.png) 横向三等分，对应绯刃、流星、狐焰。用于 `Choices.qml` 的开局选择。

```text
An original indie fantasy game class artwork atlas, landscape 3:2 format, EXACTLY THREE equal vertical paintings side-by-side placed at horizontal centers 16.67%, 50%, 83.33%. CRUCIAL: each individual painting is a vertical 1:2 rectangle occupying exactly one third of the canvas. No gutters, no frames, no text, no labels, no border, no logos. Three different dynamic action portraits of THE SAME anthropomorphic WHITE FOX wanderer with a fully animal fox head and snout, black-tipped ears, vivid red markings at the eyes, long flowing crimson scarf, dark ink-blue traveling samurai robes with delicate antique gold embroidery. Each panel features a different exciting pose. Bold silhouette, sharp graphic 2D ink animation keyframe, detailed expressive hand-painted gouache, calligraphic energy, assertive and elegant. LEFT THIRD: vermilion and warm gold swirling crescent slash. Fox in profile facing inward toward right, sprinting low through a glorious sweeping arc of fiery red and golden energy, scarlet maple leaves flying. CENTER THIRD: glowing icy cyan and turquoise star magic. The exact same fox facing us in mid-air evoking a fan of many sharp cyan glowing streaks like shooting stars arching into the sky. RIGHT THIRD: the exact same white fox facing inward toward left with one paw raised, invoking three large luminous purple spectral foxfire spirits orbiting him like comets, dramatic violet ghostly tails and lavender mountain valley mist. EACH panel has a very dark indigo black forest and sharp jagged mountain background with controlled bright light behind the character. Compose the fox with its face near the upper third of each panel and torso in the center. The bottom 15% of each panel fades into deep near-black teal. No other characters, no people. Match visual size of all three. DO NOT add text, typography, symbols, banners, card frames or any UI. These will be cropped exactly into thirds.
```

## 月纹石庭

[rift.png](../src/view/assets/eclipse/rift.png) 用于 `Arena` 的战场底图。三幕使用不同色调。

```text
Create a production quality original 2D game arena BACKGROUND ONLY in a landscape EXTREMELY WIDE 2.22:1 aspect ratio composition. A strict orthographic directly overhead top-down open moonlit stone temple courtyard for a fast fantasy action game. Moody dark Japanese painterly ink and gouache illustration with a sense of mystery, refined and detailed brush texture. There is NO horizon and NO perspective distortion. The level open flat walkable ground covers 96% of the canvas to all edges. At the EXACT CENTER an ancient large subtly engraved circular moon and thin concentric gold and jade ornament mandala inlaid into the weathered dark desaturated deep petrol blue-green stone flagstones. The large faded thin circular seal spans 68% of the image HEIGHT. Very subdued low contrast, fine, lightly mossy fractured slate paving, slight pools of hazy cool teal moonlight reflected off the flagstones. Keep all the central play area clear and DARK for legibility. At the extreme far left and extreme far right EDGES ONLY: atmosphere, cropped vermilion maple branches and worn black stone lanterns casting warm amber pools of light and dappled shadows on the slate. A few scattered individual crimson maple leaves skitter across the corners. Vignetting. No obstacles anywhere in interior, no figures or characters, no enemies, no words or letters, no interface, no grid overlay, no buttons, no icons, no border. Wide cinematic horizontal composition, usable as a full screen action game playfield.
```
