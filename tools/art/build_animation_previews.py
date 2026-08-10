#!/usr/bin/env python3
"""Build compact GIF previews for MapWar directional runtime sheets."""

from pathlib import Path
import math

from PIL import Image, ImageDraw, ImageOps


ROOT = Path(__file__).resolve().parents[2]
CHARACTERS = ROOT / "src" / "view" / "assets" / "characters"
EFFECTS = ROOT / "src" / "view" / "assets" / "effects"
OUTPUT = ROOT / "output" / "animation-previews"

DIRECTIONAL_SHEETS = {
    "hero-idle-4dir-v2": 4,
    "hero-move-4dir-v2": 6,
    "hero-attack-4dir-v3": 6,
    "hero-dash-4dir-v4": 6,
    "slime-reanimated-move-4dir-v3": 6,
    "slime-reanimated-attack-4dir-v4": 6,
}

DIRECTIONAL_FRAME_DURATIONS = {
    "hero-idle-4dir-v2": [240] * 4,
    "hero-move-4dir-v2": [50] * 6,
    "hero-attack-4dir-v3": [60] * 6,
    "hero-dash-4dir-v4": [40, 40, 40, 40, 40, 50],
    "slime-reanimated-move-4dir-v3": [70, 70, 70, 70, 70, 80],
    "slime-reanimated-attack-4dir-v4": [70] * 6,
}

HERO_ATTACK_SCALE_BY_DIRECTION = (1.214, 1.220, 1.343, 1.172)
HERO_DASH_SCALE_BY_DIRECTION_AND_FRAME = (
    (1.175, 1.175, 1.175, 1.175, 1.175, 1.175),
    (1.220, 1.220, 1.220, 1.220, 1.220, 1.220),
    (1.175, 1.175, 1.175, 1.175, 1.175, 1.175),
    (1.301, 1.301, 1.301, 1.301, 1.301, 1.301),
)

HERO_MOVE_SCALE_BY_DIRECTION = (
    (1.025, 1.025, 1.031, 1.031, 1.019, 1.025),
    (1.006, 1.006, 1.013, 1.025, 1.025, 1.032),
    (1.019, 1.038, 1.025, 1.031, 1.038, 1.031),
    (1.012, 1.012, 1.019, 1.006, 1.038, 1.025),
)
REANIMATED_BASE_SCALE = 1.70 / 1.95

PREVIEW_CELL = 160
PREVIEW_BASE_SIZE = 112
PREVIEW_FEET = (80, 146)
SOURCE_FEET = (96, 174)
SLIME_FRAME_WIDTH = 160
SLIME_ATTACK_DURATION = [70] * 6
SLIME_MOVE_DURATION = [70, 70, 70, 70, 70, 80]


def save_gif(frames: list[Image.Image], output: Path,
             durations: list[int]) -> Path:
    palette_frames = [frame.convert("P", palette=Image.Palette.ADAPTIVE)
                      for frame in frames]
    palette_frames[0].save(
        output,
        save_all=True,
        append_images=palette_frames[1:],
        duration=durations,
        loop=0,
        disposal=2,
    )
    return output


def build_directional_preview(name: str, frame_count: int,
                              output_name: str | None = None) -> Path:
    source = Image.open(CHARACTERS / f"{name}.png").convert("RGBA")
    frames: list[Image.Image] = []
    for frame_index in range(frame_count):
        canvas = Image.new("RGBA", (PREVIEW_CELL * 4, PREVIEW_CELL), (9, 21, 32, 255))
        for direction_row in range(4):
            source_frame_index = frame_index
            display_scale = 1.0
            if name == "hero-attack-4dir-v3":
                display_scale = HERO_ATTACK_SCALE_BY_DIRECTION[direction_row]
            elif name == "hero-dash-4dir-v4":
                display_scale = HERO_DASH_SCALE_BY_DIRECTION_AND_FRAME[direction_row][source_frame_index]
            elif name == "hero-move-4dir-v2":
                display_scale = HERO_MOVE_SCALE_BY_DIRECTION[direction_row][source_frame_index]
            elif name in {
                "slime-reanimated-move-4dir-v3",
                "slime-reanimated-attack-4dir-v4",
            }:
                display_scale = REANIMATED_BASE_SCALE
            rendered_size = round(PREVIEW_BASE_SIZE * display_scale)
            cell = source.crop(
                (source_frame_index * 192, direction_row * 192,
                 (source_frame_index + 1) * 192, (direction_row + 1) * 192)
            ).resize((rendered_size, rendered_size), Image.Resampling.NEAREST)
            anchor_x = round(SOURCE_FEET[0] / 192 * rendered_size)
            anchor_y = round(SOURCE_FEET[1] / 192 * rendered_size)
            canvas.alpha_composite(
                cell,
                (
                    direction_row * PREVIEW_CELL + PREVIEW_FEET[0] - anchor_x,
                    PREVIEW_FEET[1] - anchor_y,
                ),
            )
        frames.append(canvas)
    output = OUTPUT / f"{output_name or name}.gif"
    return save_gif(frames, output, DIRECTIONAL_FRAME_DURATIONS[name])


def build_flash_bomb_preview() -> Path:
    source = Image.open(EFFECTS / "flash-bomb-object-strip-v1.png").convert("RGBA")
    frames: list[Image.Image] = []
    for frame_index in range(6):
        canvas = Image.new("RGBA", (128, 128), (9, 21, 32, 255))
        cell = source.crop((frame_index * 192, 0, (frame_index + 1) * 192, 192))
        canvas.alpha_composite(cell.resize((128, 128), Image.Resampling.NEAREST))
        frames.append(canvas)
    output = OUTPUT / "flash-bomb-object-strip-v1.gif"
    return save_gif(frames, output, [140, 140, 140, 50, 90, 90])


def build_boss_attack_preview() -> Path:
    """Show the ordinary attack strips enlarged by the runtime 3x3 template."""

    sources = {
        "horizontal": Image.open(CHARACTERS / "slime-enemy-attack-strip-v2.png").convert("RGBA"),
        "down": Image.open(CHARACTERS / "slime-enemy-attack-down-strip-v3.png").convert("RGBA"),
        "up": Image.open(CHARACTERS / "slime-enemy-attack-up-strip-v3.png").convert("RGBA"),
    }
    directions = (("down", False), ("horizontal", True),
                  ("horizontal", False), ("up", False))
    tile_size = 42
    footprint = 3
    panel_width = 280
    canvas_height = 300
    frames: list[Image.Image] = []
    for frame_index in range(6):
        canvas = Image.new(
            "RGBA", (panel_width * 4, canvas_height), (9, 21, 32, 255)
        )
        for direction_index, (source_key, mirrored) in enumerate(directions):
            source = sources[source_key]
            source_height = 160 if source_key in {"down", "up"} else 128
            cell = source.crop((frame_index * SLIME_FRAME_WIDTH, 0,
                                (frame_index + 1) * SLIME_FRAME_WIDTH,
                                source_height))
            normal_factor = 2.0 if source_height == 160 else 1.6
            render_width = round(tile_size * normal_factor * footprint * 1.30)
            render_height = round(tile_size * normal_factor * footprint * 1.30)
            cell = cell.resize((render_width, render_height), Image.Resampling.NEAREST)
            if mirrored:
                cell = ImageOps.mirror(cell)
            x = direction_index * panel_width + (panel_width - render_width) // 2
            y = canvas_height - round(render_height * 0.97)
            canvas.alpha_composite(cell, (x, y))
        frames.append(canvas)
    return save_gif(frames, OUTPUT / "boss-attack-ordinary-slime-3x3.gif", [70] * 6)


def build_boss_seismic_preview() -> Path:
    """Preview the filled procedural 3x3 Boss ground field."""

    canvas_size = 760
    center = canvas_size // 2
    tile_size = 42
    footprint = 3
    radius = 8
    frames: list[Image.Image] = []
    for frame_index in range(10):
        progress = frame_index / 9
        eased = 1 - (1 - progress) ** 3
        canvas = Image.new("RGBA", (canvas_size, canvas_size), (9, 21, 32, 255))
        overlay = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
        draw = ImageDraw.Draw(overlay)
        field_radius = tile_size * (radius + 0.48)
        pulse = 0.5 + 0.5 * math.sin(progress * math.pi * 8)
        draw.ellipse(
            (center - field_radius, center - field_radius,
             center + field_radius, center + field_radius),
            fill=(169, 83, 47, round(255 * (0.14 + pulse * 0.055))),
            outline=(239, 189, 112, round(255 * (0.58 + pulse * 0.18))),
            width=3,
        )
        for mark in range(18):
            mark_angle = mark * 2.3999632297
            mark_radius = field_radius * (0.22 + (mark % 6) * 0.115)
            x = center + math.cos(mark_angle) * mark_radius
            y = center + math.sin(mark_angle) * mark_radius
            size = max(1.5, tile_size * (0.035 + (mark % 3) * 0.012))
            draw.rectangle(
                (round(x - size), round(y - size * 0.35),
                 round(x + size), round(y + size * 0.35)),
                fill=(115, 69, 45, 86),
            )
        wave_radius = tile_size * footprint * 0.48 + tile_size * (radius + 0.65) * eased
        arc_start = -math.pi * 0.84 + progress * 0.22
        arc_span = math.pi * (0.22 + 0.08 * (1 - progress))
        alpha = round(190 * (0.78 - progress * 0.34))
        box = (center - wave_radius, center - wave_radius,
               center + wave_radius, center + wave_radius)
        for arc in range(3):
            segment_start = arc_start + arc * math.pi * 2 / 3
            draw.arc(box, math.degrees(segment_start),
                     math.degrees(segment_start + arc_span),
                     fill=(228, 169, 87, alpha), width=3)
        for shard in range(14):
            phase = (shard * 0.61803398875) % 1
            distance = tile_size * footprint * (0.18 + phase * 0.24)
            distance += tile_size * (radius + 0.65) * eased * (0.56 + (shard % 4) * 0.11)
            angle = shard * math.pi * 2 / 14 + 0.16
            lift = math.sin(min(1, progress * 1.18) * math.pi) * tile_size \
                * (0.22 + (shard % 3) * 0.10)
            x = center + math.cos(angle) * distance
            y = center + math.sin(angle) * distance - lift
            size = max(2, round(tile_size * (0.045 + (shard % 3) * 0.018)))
            color = ((225, 172, 103, 170) if shard % 3 == 0 else
                     (155, 101, 58, 170) if shard % 3 == 1 else (101, 66, 44, 170))
            draw.rectangle((round(x - size * 0.55), round(y - size * 0.32),
                           round(x + size * 0.55), round(y + size * 0.32)),
                          fill=color)
        canvas.alpha_composite(overlay)
        frames.append(canvas)
    return save_gif(frames, OUTPUT / "boss-seismic-wave-runtime.gif", [65] * 10)


def _slime_sources(kind: str) -> tuple[tuple[str, str, int, float], ...]:
    return (
        (f"slime-enemy-{kind}-strip-v2.png",
         f"slime-enemy-{kind}-strip-v2-poison-v1.png", 128, 1.6),
        (f"slime-enemy-{kind}-down-strip-v3.png",
         f"slime-enemy-{kind}-down-strip-v3-poison-v1.png", 160, 2.0),
        (f"slime-enemy-{kind}-up-strip-v3.png",
         f"slime-enemy-{kind}-up-strip-v3-poison-v1.png", 160, 2.0),
    )


def build_poison_comparison(kind: str) -> Path:
    """Render normal/poison pairs from the same strips selected by QML."""

    tile_size = 42
    panel_width = 112
    canvas_height = 128
    loaded = [
        (Image.open(CHARACTERS / normal).convert("RGBA"),
         Image.open(CHARACTERS / poison).convert("RGBA"),
         source_height, draw_factor)
        for normal, poison, source_height, draw_factor in _slime_sources(kind)
    ]
    frames: list[Image.Image] = []
    for frame_index in range(6):
        canvas = Image.new("RGBA", (panel_width * 6, canvas_height), (9, 21, 32, 255))
        for direction_index, (normal, poison, source_height, draw_factor) in enumerate(loaded):
            draw_width = round(tile_size * 2.0)
            draw_height = round(tile_size * draw_factor)
            for state_index, source in enumerate((normal, poison)):
                cell = source.crop(
                    (frame_index * SLIME_FRAME_WIDTH, 0,
                     (frame_index + 1) * SLIME_FRAME_WIDTH, source_height)
                ).resize((draw_width, draw_height), Image.Resampling.NEAREST)
                panel = direction_index * 2 + state_index
                x = panel * panel_width + (panel_width - draw_width) // 2
                y = canvas_height - draw_height - 5
                canvas.alpha_composite(cell, (x, y))
        frames.append(canvas)

    output = OUTPUT / f"poisoned-slime-{kind}-runtime.gif"
    durations = SLIME_MOVE_DURATION if kind == "move" else SLIME_ATTACK_DURATION
    return save_gif(frames, output, durations)


def build_retribution_preview() -> Path:
    """Recreate the QML ring formula over the exact runtime idle hero cell."""

    tile_size = 42
    canvas_size = 160
    center = canvas_size // 2
    feet_y = center + round((0.92 - 0.5) * tile_size)
    hero_scale = tile_size * 1.95 / 192
    hero_size = round(192 * hero_scale)
    hero_sheet = Image.open(CHARACTERS / "hero-idle-4dir-v2.png").convert("RGBA")
    hero = hero_sheet.crop((0, 0, 192, 192)).resize(
        (hero_size, hero_size), Image.Resampling.NEAREST
    )
    anchor_x = round(SOURCE_FEET[0] / 192 * hero_size)
    anchor_y = round(SOURCE_FEET[1] / 192 * hero_size)
    radius = tile_size * 0.48
    frames: list[Image.Image] = []
    for frame_index in range(6):
        progress = frame_index / 5
        inverse = 1 - progress
        expansion = 1 - inverse * inverse * inverse
        pulse = max(0.0, math.sin(progress * math.pi))
        canvas = Image.new("RGBA", (canvas_size, canvas_size), (9, 21, 32, 255))
        canvas.alpha_composite(hero, (center - anchor_x, feet_y - anchor_y))
        overlay = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
        draw = ImageDraw.Draw(overlay)
        rings = (
            (radius * (0.52 + expansion * 0.38), (255, 255, 255, round(255 * pulse)),
             max(2, round(radius * 0.14))),
            (radius * (0.82 + expansion * 0.52), (217, 184, 102, round(255 * pulse * 0.72)),
             max(1, round(radius * 0.08))),
        )
        for ring_radius, color, width in rings:
            bounds = (center - ring_radius, center - ring_radius,
                      center + ring_radius, center + ring_radius)
            draw.ellipse(bounds, outline=color, width=width)
        canvas.alpha_composite(overlay)
        frames.append(canvas)

    return save_gif(frames, OUTPUT / "retribution-flash-runtime.gif", [30] * 6)


def _zigzag_points(start: tuple[float, float], end: tuple[float, float],
                   amplitude: float, seed: float) -> list[tuple[float, float]]:
    start_x, start_y = start
    end_x, end_y = end
    dx = end_x - start_x
    dy = end_y - start_y
    length = max(0.001, math.hypot(dx, dy))
    normal_x = -dy / length
    normal_y = dx / length
    points = [start]
    for index in range(1, 4):
        progress = index / 4
        side = -1 if index % 2 == 0 else 1
        jitter = amplitude * side * (0.72 + 0.16 * math.sin(seed * 1.7 + index * 2.1))
        points.append((
            start_x + dx * progress + normal_x * jitter,
            start_y + dy * progress + normal_y * jitter,
        ))
    points.append(end)
    return points


def build_explosion_zigzag_preview() -> Path:
    """Render the constant-cost five-center detonation used by QML."""

    tile_size = 30
    canvas_size = 520
    origin = canvas_size // 2
    offset = 112
    centers = (
        (origin, origin),
        (origin + offset, origin),
        (origin - offset, origin),
        (origin, origin + offset),
        (origin, origin - offset),
    )
    radius = 3
    frames: list[Image.Image] = []
    for frame_index in range(8):
        progress = frame_index / 7
        eased = 1 - (1 - progress) ** 3
        canvas = Image.new("RGBA", (canvas_size, canvas_size), (9, 21, 32, 255))
        overlay = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
        draw = ImageDraw.Draw(overlay)
        fade = round(255 * (1 - progress * 0.82))
        visual_radius = tile_size * (radius + 0.58) * (0.82 + eased * 0.18)
        for center_x, center_y in centers:
            diamond = (
                (center_x, center_y - visual_radius),
                (center_x + visual_radius, center_y),
                (center_x, center_y + visual_radius),
                (center_x - visual_radius, center_y),
            )
            draw.polygon(diamond, fill=(54, 205, 236, round(fade * 0.13)))
            draw.line((*diamond, diamond[0]), fill=(140, 236, 255, round(fade * 0.58)),
                      width=2, joint="curve")

        branch_length = visual_radius * (0.54 + progress * 0.16)
        diagonal = branch_length * 0.72
        for center_index, (center_x, center_y) in enumerate(centers):
            amplitude = tile_size * 0.09 * (1 - progress * 0.32)
            branches = (
                ((center_x - branch_length, center_y),
                 (center_x + branch_length, center_y), 17),
                ((center_x, center_y - branch_length),
                 (center_x, center_y + branch_length), 23),
                ((center_x - diagonal, center_y - diagonal),
                 (center_x + diagonal, center_y + diagonal), 31),
                ((center_x - diagonal, center_y + diagonal),
                 (center_x + diagonal, center_y - diagonal), 37),
            )
            for start, end, seed in branches:
                draw.line(
                    _zigzag_points(start, end, amplitude,
                                   seed + center_index * 11),
                    fill=(114, 232, 255, fade),
                    width=2,
                    joint="curve",
                )

        for link_index in range(1, len(centers)):
            draw.line(
                _zigzag_points(centers[0], centers[link_index],
                               tile_size * 0.08, 47 + link_index * 19),
                fill=(199, 247, 255, round(fade * 0.72)),
                width=1,
                joint="curve",
            )
        canvas.alpha_composite(overlay)
        frames.append(canvas)
    return save_gif(frames, OUTPUT / "explosion-zigzag-runtime.gif", [65] * 8)


def build_strip_preview(source_name: str, frame_count: int, cell_size: int,
                        output_name: str, display_size: int) -> Path:
    """Preview the exact transparent strip cells used by the QML effect layer."""

    source = Image.open(EFFECTS / source_name).convert("RGBA")
    frames: list[Image.Image] = []
    canvas_size = max(192, display_size + 48)
    for frame_index in range(frame_count):
        canvas = Image.new("RGBA", (canvas_size, canvas_size), (9, 21, 32, 255))
        cell = source.crop((frame_index * cell_size, 0,
                            (frame_index + 1) * cell_size, cell_size))
        cell = cell.resize((display_size, display_size), Image.Resampling.NEAREST)
        canvas.alpha_composite(cell,
                               ((canvas_size - display_size) // 2,
                                (canvas_size - display_size) // 2))
        frames.append(canvas)
    return save_gif(frames, OUTPUT / output_name, [70] * frame_count)


def main() -> int:
    OUTPUT.mkdir(parents=True, exist_ok=True)
    outputs = [build_directional_preview(name, count)
               for name, count in DIRECTIONAL_SHEETS.items()]
    outputs.append(build_directional_preview(
        "slime-reanimated-attack-4dir-v4", 6,
        "reanimated-ally-attack-runtime"))
    outputs.append(build_poison_comparison("move"))
    outputs.append(build_poison_comparison("attack"))
    outputs.append(build_retribution_preview())
    outputs.append(build_explosion_zigzag_preview())
    outputs.append(build_flash_bomb_preview())
    outputs.append(build_boss_attack_preview())
    outputs.append(build_boss_seismic_preview())
    outputs.append(build_strip_preview(
        "boss-entry-strip-v1.png", 8, 192, "boss-entry-runtime.gif", 168))
    outputs.append(build_strip_preview(
        "stone-break-strip-v1.png", 6, 128, "stone-break-runtime.gif", 128))
    outputs.append(build_strip_preview(
        "stone-break-boulder-strip-v1.png", 6, 128,
        "stone-break-boulder-runtime.gif", 128))
    for output in outputs:
        print(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
