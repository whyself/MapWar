#!/usr/bin/env python3
"""Build deterministic Boss-entry and stone-break runtime strips.

The game loads the PNG strips through Qt resources. The matching GIFs are
assembled by build_animation_previews.py from these exact cells for review.
"""

from __future__ import annotations

import math
from pathlib import Path

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
EFFECTS = ROOT / "src" / "view" / "assets" / "effects"
MAP_ASSETS = ROOT / "src" / "view" / "assets" / "map"

ENTRY_FRAMES = 8
ENTRY_CELL = 192
STONE_FRAMES = 6
STONE_CELL = 128


def build_boss_entry_strip(destination: Path = EFFECTS / "boss-entry-strip-v1.png") -> Path:
    output = Image.new("RGBA", (ENTRY_FRAMES * ENTRY_CELL, ENTRY_CELL), (0, 0, 0, 0))
    for frame in range(ENTRY_FRAMES):
        progress = frame / (ENTRY_FRAMES - 1)
        cell = Image.new("RGBA", (ENTRY_CELL, ENTRY_CELL), (0, 0, 0, 0))
        draw = ImageDraw.Draw(cell)
        center_x = ENTRY_CELL // 2
        ground_y = 154
        # The landing cue is a compact dust burst. It intentionally uses filled
        # fragments instead of persistent streaks so the Boss remains readable.
        dust_alpha = round(120 * (0.35 + progress * 0.65))
        dust_radius = 10 + progress * 48
        draw.ellipse((center_x - dust_radius, ground_y - dust_radius * 0.24,
                      center_x + dust_radius, ground_y + dust_radius * 0.24),
                     fill=(165, 203, 214, round(dust_alpha * 0.45)))
        for shard in range(18):
            angle = shard * math.pi * 2 / 14 + 0.21
            distance = 8 + progress * 42 + (shard % 4) * 3
            lift = math.sin(min(1.0, progress * 1.25) * math.pi) * (9 + (shard % 3) * 4)
            x = center_x + math.cos(angle) * distance
            y = ground_y + math.sin(angle) * distance * 0.28 - lift
            size = 2 + shard % 3
            color = ((215, 178, 105, round(190 * (1 - progress * 0.55)))
                     if shard % 3 == 0 else
                     (122, 177, 190, round(160 * (1 - progress * 0.55))))
            draw.polygon([(round(x - size), round(y + size * 0.4)),
                          (round(x + size * 0.8), round(y)),
                          (round(x), round(y - size))], fill=color)

        output.alpha_composite(cell, (frame * ENTRY_CELL, 0))

    destination.parent.mkdir(parents=True, exist_ok=True)
    output.save(destination)
    return destination


def _rock_cutout(source_path: Path) -> Image.Image:
    source = Image.open(source_path).convert("RGBA")
    pixels = source.load()
    for y in range(source.height):
        for x in range(source.width):
            r, g, b, _ = pixels[x, y]
            # The obstacle atlas is rendered over grass. Remove only the
            # saturated green backdrop while retaining grey rock shading.
            if g > r * 1.18 and g > b * 1.12:
                pixels[x, y] = (r, g, b, 0)
            else:
                pixels[x, y] = (r, g, b, 255)
    return source


def build_stone_break_strip(
    destination: Path = EFFECTS / "stone-break-strip-v1.png",
    source_path: Path = MAP_ASSETS / "obstacle-ai-split-rock-v2.png",
) -> Path:
    rock = _rock_cutout(source_path).resize((76, 76), Image.Resampling.NEAREST)
    output = Image.new("RGBA", (STONE_FRAMES * STONE_CELL, STONE_CELL), (0, 0, 0, 0))
    for frame in range(STONE_FRAMES):
        progress = frame / (STONE_FRAMES - 1)
        cell = Image.new("RGBA", (STONE_CELL, STONE_CELL), (0, 0, 0, 0))
        draw = ImageDraw.Draw(cell)
        if frame < 3:
            rock_alpha = max(0, round(255 * (1.0 - progress * 1.28)))
            rock_layer = rock.copy()
            rock_layer.putalpha(rock_layer.getchannel("A").point(
                lambda value: value * rock_alpha // 255))
            cell.alpha_composite(rock_layer, (26, 22 - frame * 3))

        for shard in range(16):
            angle = shard * math.pi * 2 / 16 + 0.18
            distance = 7 + progress * 42 + (shard % 4) * 3
            x = STONE_CELL / 2 + math.cos(angle) * distance
            y = 60 + math.sin(angle) * distance * 0.72 - math.sin(progress * math.pi) * (8 + shard % 3 * 4)
            size = 2 + shard % 4
            alpha = round(225 * (0.35 + progress * 0.65) * (1.0 - progress * 0.58))
            color = ((173, 181, 194, alpha) if shard % 3 == 0
                     else (104, 117, 138, alpha) if shard % 3 == 1
                     else (65, 79, 99, alpha))
            draw.polygon([(round(x - size), round(y + size)),
                          (round(x + size), round(y)),
                          (round(x), round(y - size))], fill=color)

        output.alpha_composite(cell, (frame * STONE_CELL, 0))

    destination.parent.mkdir(parents=True, exist_ok=True)
    output.save(destination)
    return destination


def main() -> int:
    print(build_boss_entry_strip())
    print(build_stone_break_strip())
    print(build_stone_break_strip(
        EFFECTS / "stone-break-boulder-strip-v1.png",
        MAP_ASSETS / "obstacle-ai-boulder-cluster-v2.png",
    ))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
