#!/usr/bin/env python3
"""Build normalized native four-direction reanimated slime sheets.

The source art contains deliberately different poses, but a few generated
frames also have materially different occupied sizes.  The runtime needs the
pose variation without a visible size jump, so each frame is normalized around
the dominant slime component while retaining the original pixels and effects.
"""

from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image

import build_character_animation_assets as character_builder
from build_character_animation_assets import build_sheet


ROOT = Path(__file__).resolve().parents[2]
SOURCE_DIR = ROOT / "art_reference" / "generated"
OUTPUT_DIR = ROOT / "src" / "view" / "assets" / "characters"

SHEETS = (
    (
        "slime-reanimated-move-4dir-transparent-v1.png",
        "slime-reanimated-move-4dir-v3.png",
        136,
    ),
    (
        "slime-reanimated-attack-4dir-transparent-v1.png",
        "slime-reanimated-attack-4dir-v4.png",
        128,
    ),
)

CELL_SIZE = character_builder.CELL_SIZE
FEET_ANCHOR = character_builder.FEET_ANCHOR
TRANSPARENT_EDGE = character_builder.TRANSPARENT_EDGE


def _largest_component_box(frame: Image.Image) -> tuple[int, int, int, int]:
    """Return the bbox of the dominant visible component in one cell."""

    alpha = frame.getchannel("A")
    pixels = alpha.load()
    visited: set[tuple[int, int]] = set()
    largest: tuple[int, tuple[int, int, int, int]] | None = None
    for y in range(CELL_SIZE):
        for x in range(CELL_SIZE):
            if pixels[x, y] < 64 or (x, y) in visited:
                continue
            stack = [(x, y)]
            visited.add((x, y))
            points: list[tuple[int, int]] = []
            while stack:
                point_x, point_y = stack.pop()
                points.append((point_x, point_y))
                for offset_y in (-1, 0, 1):
                    for offset_x in (-1, 0, 1):
                        next_x = point_x + offset_x
                        next_y = point_y + offset_y
                        next_point = (next_x, next_y)
                        if (
                            0 <= next_x < CELL_SIZE
                            and 0 <= next_y < CELL_SIZE
                            and next_point not in visited
                            and pixels[next_x, next_y] >= 64
                        ):
                            visited.add(next_point)
                            stack.append(next_point)
            xs = [point[0] for point in points]
            ys = [point[1] for point in points]
            candidate = (len(points), (min(xs), min(ys), max(xs) + 1, max(ys) + 1))
            if largest is None or candidate[0] > largest[0]:
                largest = candidate
    if largest is None:
        raise ValueError("A reanimated frame contains no visible component")
    return largest[1]


def _normalized_frame(frame: Image.Image, target_extent: int) -> Image.Image:
    """Scale one frame around its body and place its feet on the shared anchor."""

    full_box = frame.getchannel("A").getbbox()
    if full_box is None:
        raise ValueError("A reanimated frame contains no visible pixels")
    body_box = _largest_component_box(frame)
    body_extent = max(body_box[2] - body_box[0], body_box[3] - body_box[1])
    full_width = full_box[2] - full_box[0]
    full_height = full_box[3] - full_box[1]
    body_center_x = character_builder._core_center_x(frame)
    left_extent = max(1, body_center_x - full_box[0])
    right_extent = max(1, full_box[2] - body_center_x)
    top_extent = max(1, body_box[3] - full_box[1])
    bottom_extent = max(0, full_box[3] - body_box[3])
    scale = min(
        target_extent / max(1, body_extent),
        (CELL_SIZE - TRANSPARENT_EDGE * 2) / max(1, full_width),
        (CELL_SIZE - TRANSPARENT_EDGE * 2) / max(1, full_height),
        (FEET_ANCHOR[0] - TRANSPARENT_EDGE) / left_extent,
        (CELL_SIZE - TRANSPARENT_EDGE - FEET_ANCHOR[0]) / right_extent,
        (FEET_ANCHOR[1] - TRANSPARENT_EDGE) / top_extent,
    )
    if bottom_extent > 0:
        scale = min(
            scale,
            (CELL_SIZE - TRANSPARENT_EDGE - FEET_ANCHOR[1]) / bottom_extent,
        )
    # Avoid making a small contact-sheet artifact dominate the sprite while
    # still allowing compact poses to match the normal body footprint.
    scale = min(1.35, max(0.55, scale))
    scaled = frame.resize(
        (max(1, round(CELL_SIZE * scale)), max(1, round(CELL_SIZE * scale))),
        Image.Resampling.NEAREST,
    )
    scaled_body_box = tuple(round(value * scale) for value in body_box)
    offset_x = round(FEET_ANCHOR[0] - body_center_x * scale)
    offset_y = round(FEET_ANCHOR[1] - scaled_body_box[3])

    # Keep every visible pixel inside the runtime's transparent safety border.
    scaled_full_box = scaled.getchannel("A").getbbox()
    if scaled_full_box is None:
        raise ValueError("A normalized reanimated frame became empty")
    placed_box = (
        scaled_full_box[0] + offset_x,
        scaled_full_box[1] + offset_y,
        scaled_full_box[2] + offset_x,
        scaled_full_box[3] + offset_y,
    )
    if placed_box[3] > FEET_ANCHOR[1]:
        offset_y -= placed_box[3] - FEET_ANCHOR[1]
    if scaled_full_box[1] + offset_y < TRANSPARENT_EDGE:
        offset_y += TRANSPARENT_EDGE - (scaled_full_box[1] + offset_y)

    normalized = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
    normalized.alpha_composite(scaled, (offset_x, offset_y))
    return normalized


def normalize_sheet(source: Path, destination: Path, target_extent: int) -> Path:
    """Normalize an already cleaned 6x4 sheet frame by frame."""

    with Image.open(source) as opened:
        image = opened.convert("RGBA")
    output = Image.new("RGBA", image.size, (0, 0, 0, 0))
    for row in range(4):
        for column in range(6):
            frame = image.crop(
                (column * CELL_SIZE, row * CELL_SIZE,
                 (column + 1) * CELL_SIZE, (row + 1) * CELL_SIZE)
            )
            normalized = _normalized_frame(frame, target_extent)
            output.alpha_composite(normalized, (column * CELL_SIZE, row * CELL_SIZE))
    destination.parent.mkdir(parents=True, exist_ok=True)
    output.save(destination)
    return destination


def main() -> int:
    with TemporaryDirectory() as temporary:
        temporary_root = Path(temporary)
        for source_name, output_name, target_extent in SHEETS:
            cleaned = build_sheet(
                SOURCE_DIR / source_name,
                temporary_root / output_name,
                columns=6,
                remove_top_artifacts=True,
                remove_bottom_artifacts=True,
            )
            output = normalize_sheet(
                cleaned,
                OUTPUT_DIR / output_name,
                target_extent,
            )
            print(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
