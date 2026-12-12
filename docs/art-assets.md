> 经典版历史记录。月蚀行者版请参阅 [源码结构](source-structure.md) 和 [新版美术记录](eclipse-art.md)。

# MapWar Art Asset Sources

## Protagonist combat animation and flash-bomb

The active protagonist sheets were generated with the built-in image tool,
using `hero-directional-master-v1.png` as the identity, armour, weapon, and
palette reference. The runtime palette remains dark navy `#101B29`, metallic
silver `#EAF4FA`, and cyan energy `#5FE5FF`. Direction rows are always down,
left, right, and up. Idle uses four frames; movement, dual-blade attack, and
dash use six frames. Every runtime cell is 192×192 RGBA with a shared feet
anchor at `(96, 174)` and an eight-pixel transparent safety edge.

The flash-bomb is a separate six-frame gameplay object rather than part of the
hero sheet. Its frames are closed, core-lit, airborne rotation, landing
compression, opened charge, and maximum blue-white charge. The original
runtime strip remains `flash-bomb-object-strip-v1.png`; its own center anchor
is `(96, 96)`. The runtime keeps the original lightweight charge ring and
spark presentation around that object without repainting its body.

Boss contact attacks reuse the ordinary slime attack strips, uniformly enlarged
from the one-cell template to fill the three-tile footprint. Boss area attacks
use one lightweight Canvas seismic field centered on that 3x3 footprint, with a
transparent soil fill, moving amber arcs, and a bounded dirt-shard set.
The two native stone-break strips are generated separately from the split-rock
and boulder-cluster game tiles. They retain each stone's existing palette and
use fragments only; neither strip has a white crack overlay.

Reanimated slimes use separate friendly movement and attack sheets. Their pale
ice-blue body, metallic silver rim, and small gold soul core replace UI letters
or faction boxes. `tools/art/build_character_animation_assets.py` and
`tools/art/build_effect_animation_assets.py` normalize generated masters into
the fixed runtime contracts. `tools/art/build_animation_previews.py` produces
the review GIFs under `output/animation-previews/`.

## Active AI natural battlefield v2

The active battlefield tiles were
generated with the built-in image generation tool at high visual fidelity,
using the earlier AI meadow atlas only as a style reference. Runtime terrain is
deliberately limited to one identical bright meadow tile and two large stone
obstacle families: an upright split rock and a rounded boulder cluster. Flowers
and decorative grass are not used. Keeping two obstacle families limits the
future destruction animation workload to two four-stage frame sets.

`tools/art/build_ai_natural_terrain.py` safely crops away model-drawn cell
boundaries, places every stone on the same grass background, downsamples each
asset to one native 42×42 file, and writes exactly three compiled PNGs:
`terrain-ai-grass-v2.png`, `obstacle-ai-split-rock-v2.png`, and
`obstacle-ai-boulder-cluster-v2.png`.
`GameScene.qml` overlaps adjacent tiles by one pixel to prevent subpixel seams
while the camera moves.

## BAC natural battlefield (source-only)

The battlefield uses three separately generated runtime atlases. Keeping the
source families separate preserves their licensing boundaries and makes future
replacement straightforward. Original downloaded packs under `art_reference/`
are reference inputs and are not included in the Qt resource bundle.

| Role | Selection | Source | Runtime treatment |
| --- | --- | --- | --- |
| Grass base | B | [PixAdvent Grasslands Basic](https://longtrailassets.itch.io/top-down-adventure-sprites-grasslands) | Bright natural-green recolour; eight deterministic ground variants. |
| Stone obstacles | A | [Cainos Pixel Art Top Down Basic](https://cainos.itch.io/pixel-art-top-down-basic) | Warm neutral recolour, size normalization, local moss and ground-shadow redraw. |
| Tall grass and flowers | C | [Mochii's Plains Tileset](https://pixelmochii.itch.io/mochii-plains) | Separate transparent flora layer; green normalization plus locally redrawn tall grass and red flower accents. |

### License notes

- Cainos permits commercial and non-commercial project use and modification;
  credit is not required. The original assets may not be redistributed.
- PixAdvent Grasslands Basic is supplied for use in projects; credit is
  appreciated but not required. The original pack is not redistributed here.
- Mochii's page specifies Creative Commons Attribution-ShareAlike 4.0 for the
  plains tileset. Credit Mochii and retain the applicable CC BY-SA 4.0 notice
  for the generated flora atlas when distributing the game.

These atlases are retained as reproducible source-generation outputs and are
not loaded by the current AI battlefield runtime. The active runtime files
are listed in the section above. The optional generated files are:

- `terrain-natural-grass-atlas-v1.png`
- `terrain-natural-stone-atlas-v1.png`
- `terrain-natural-flora-atlas-v1.png`
