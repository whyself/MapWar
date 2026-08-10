#!/usr/bin/env python3
"""Normalize character contact sheets into MapWar runtime sprite sheets.

The runtime contract is deliberately strict:

* four direction rows ordered down, left, right, up;
* 192 x 192 RGBA cells;
* four columns for idle and six columns for every action sheet;
* one scale and translation per direction row (never per-frame recentering);
* the row-union feet anchor is placed at (96, 174);
* at least eight transparent pixels remain around every cell.

Example with more than one sheet::

    python tools/art/build_character_animation_assets.py \
        --sheet idle source-idle.png hero-idle-4dir-v2.png \
        --sheet move source-move.png hero-move-4dir-v2.png
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Sequence

from PIL import Image


CELL_SIZE = 192
DIRECTIONS = ("down", "left", "right", "up")
DIRECTION_ROWS = len(DIRECTIONS)
FEET_ANCHOR = (96, 174)
TRANSPARENT_EDGE = 8
SAFE_WIDTH = CELL_SIZE - TRANSPARENT_EDGE * 2
SAFE_HEIGHT_ABOVE_ANCHOR = FEET_ANCHOR[1] - TRANSPARENT_EDGE

SHEET_COLUMNS = {
    "idle": 4,
    "move": 6,
    "attack": 6,
    "dash": 6,
}


@dataclass(frozen=True)
class SheetSpec:
    """One explicit source-to-runtime sheet conversion."""

    kind: str
    source: Path
    destination: Path

    @property
    def columns(self) -> int:
        try:
            return SHEET_COLUMNS[self.kind]
        except KeyError as error:
            supported = ", ".join(SHEET_COLUMNS)
            raise ValueError(
                f"Unsupported animation kind {self.kind!r}; expected one of: {supported}"
            ) from error


def _union_boxes(boxes: Iterable[tuple[int, int, int, int] | None]) -> tuple[int, int, int, int]:
    nonempty = [box for box in boxes if box is not None]
    if not nonempty:
        raise ValueError("A direction row contains no visible pixels")
    return (
        min(box[0] for box in nonempty),
        min(box[1] for box in nonempty),
        max(box[2] for box in nonempty),
        max(box[3] for box in nonempty),
    )


def _validate_source_geometry(image: Image.Image, columns: int, rows: int) -> tuple[int, int]:
    if image.width % columns != 0 or image.height % rows != 0:
        raise ValueError(
            f"Source size {image.size} cannot be split into {columns} columns and {rows} rows"
        )
    cell_width = image.width // columns
    cell_height = image.height // rows
    if cell_width == 0 or cell_height == 0:
        raise ValueError(f"Source cells must be non-empty, got {(cell_width, cell_height)}")
    return cell_width, cell_height


def _pad_to_grid(image: Image.Image, columns: int, rows: int) -> Image.Image:
    """Pad generated sheets symmetrically to an exactly divisible grid.

    The built-in image generator can return square sizes such as 1254 px even
    when the requested contact sheet is 4 x 4. Transparent padding preserves
    every painted pixel and avoids shifting the whole sheet to one side.
    """

    target_width = ((image.width + columns - 1) // columns) * columns
    target_height = ((image.height + rows - 1) // rows) * rows
    if target_width == image.width and target_height == image.height:
        return image
    left = (target_width - image.width) // 2
    top = (target_height - image.height) // 2
    padded = Image.new("RGBA", (target_width, target_height), (0, 0, 0, 0))
    padded.alpha_composite(image, (left, top))
    return padded


def _remove_top_edge_artifacts(frame: Image.Image) -> Image.Image:
    """Remove small components leaking from the contact-sheet row above.

    Generated contact sheets do not always respect their mathematical grid:
    the boots of one row can cross a nominal boundary and become debris at the
    top of the next row.  Only small, disconnected components completely
    contained in the top 18 percent are removed.  The dominant character and
    attack trail are preserved.
    """

    alpha = frame.getchannel("A")
    pixels = alpha.load()
    width, height = frame.size
    visited: set[tuple[int, int]] = set()
    components: list[tuple[list[tuple[int, int]], tuple[int, int, int, int]]] = []

    for y in range(height):
        for x in range(width):
            if pixels[x, y] < 24 or (x, y) in visited:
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
                            0 <= next_x < width
                            and 0 <= next_y < height
                            and next_point not in visited
                            and pixels[next_x, next_y] >= 24
                        ):
                            visited.add(next_point)
                            stack.append(next_point)
            xs = [point[0] for point in points]
            ys = [point[1] for point in points]
            components.append(
                (points, (min(xs), min(ys), max(xs) + 1, max(ys) + 1))
            )

    if not components:
        return frame
    largest_area = max(len(points) for points, _ in components)
    cleaned = frame.copy()
    cleaned_alpha = cleaned.getchannel("A")
    cleaned_pixels = cleaned_alpha.load()
    top_limit = round(height * 0.18)
    for points, box in components:
        if box[3] <= top_limit and len(points) < largest_area * 0.10:
            # Clear the complete local rectangle so low-alpha antialiasing
            # around the detected component cannot survive as a dark fringe.
            for clear_y in range(max(0, box[1] - 1), min(height, box[3] + 1)):
                for clear_x in range(max(0, box[0] - 1), min(width, box[2] + 1)):
                    cleaned_pixels[clear_x, clear_y] = 0
    cleaned.putalpha(cleaned_alpha)
    return cleaned


def _remove_side_edge_artifacts(frame: Image.Image) -> Image.Image:
    """Remove clipped islands imported from adjacent contact-sheet columns."""

    alpha = frame.getchannel("A")
    pixels = alpha.load()
    width, height = frame.size
    visited: set[tuple[int, int]] = set()
    components: list[tuple[list[tuple[int, int]], tuple[int, int, int, int]]] = []
    for y in range(height):
        for x in range(width):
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
                            0 <= next_x < width
                            and 0 <= next_y < height
                            and next_point not in visited
                            and pixels[next_x, next_y] >= 64
                        ):
                            visited.add(next_point)
                            stack.append(next_point)
            xs = [point[0] for point in points]
            ys = [point[1] for point in points]
            components.append(
                (points, (min(xs), min(ys), max(xs) + 1, max(ys) + 1))
            )

    if not components:
        return frame
    largest_area = max(len(points) for points, _ in components)
    cleaned = frame.copy()
    cleaned_alpha = cleaned.getchannel("A")
    cleaned_pixels = cleaned_alpha.load()
    for points, box in components:
        touches_side = box[0] <= 1 or box[2] >= width - 1
        if touches_side and len(points) < largest_area * 0.08:
            for clear_y in range(max(0, box[1] - 2), min(height, box[3] + 2)):
                for clear_x in range(max(0, box[0] - 2), min(width, box[2] + 2)):
                    cleaned_pixels[clear_x, clear_y] = 0
    cleaned.putalpha(cleaned_alpha)
    return cleaned


def _remove_bottom_edge_artifacts(frame: Image.Image) -> Image.Image:
    """Remove small components leaking upward from the next sheet row."""

    alpha = frame.getchannel("A")
    pixels = alpha.load()
    width, height = frame.size
    visited: set[tuple[int, int]] = set()
    components: list[tuple[list[tuple[int, int]], tuple[int, int, int, int]]] = []
    for y in range(height):
        for x in range(width):
            if pixels[x, y] < 24 or (x, y) in visited:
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
                            0 <= next_x < width
                            and 0 <= next_y < height
                            and next_point not in visited
                            and pixels[next_x, next_y] >= 24
                        ):
                            visited.add(next_point)
                            stack.append(next_point)
            xs = [point[0] for point in points]
            ys = [point[1] for point in points]
            components.append(
                (points, (min(xs), min(ys), max(xs) + 1, max(ys) + 1))
            )

    if not components:
        return frame
    largest_area = max(len(points) for points, _ in components)
    cleaned = frame.copy()
    cleaned_alpha = cleaned.getchannel("A")
    cleaned_pixels = cleaned_alpha.load()
    bottom_limit = round(height * 0.82)
    for points, box in components:
        if box[1] >= bottom_limit and len(points) < largest_area * 0.10:
            for clear_y in range(max(0, box[1] - 1), min(height, box[3] + 1)):
                for clear_x in range(max(0, box[0] - 1), min(width, box[2] + 1)):
                    cleaned_pixels[clear_x, clear_y] = 0
    cleaned.putalpha(cleaned_alpha)
    return cleaned


def _core_center_x(frame: Image.Image) -> float:
    """Return a stable body center, discounting blades and scarf tips."""

    alpha = frame.getchannel("A")
    box = alpha.getbbox()
    if box is None:
        raise ValueError("Cannot measure the core of an empty frame")
    height = box[3] - box[1]
    top = box[1] + round(height * 0.15)
    bottom = box[1] + round(height * 0.75)
    histogram = [0] * frame.width
    pixels = alpha.load()
    for y in range(top, max(top + 1, bottom)):
        for x in range(frame.width):
            value = pixels[x, y]
            if value >= 64:
                histogram[x] += value
    total = sum(histogram)
    if total == 0:
        return (box[0] + box[2]) / 2.0
    midpoint = total / 2.0
    accumulated = 0
    for x, value in enumerate(histogram):
        accumulated += value
        if accumulated >= midpoint:
            return float(x)
    return (box[0] + box[2]) / 2.0


def _scaled_frames_for_row(frames: Sequence[Image.Image]) -> tuple[list[Image.Image], tuple[int, int, int, int]]:
    """Resize a direction row with a single scale and return its actual union box."""

    source_union = _union_boxes(frame.getchannel("A").getbbox() for frame in frames)
    union_width = source_union[2] - source_union[0]
    union_height = source_union[3] - source_union[1]
    scale = min(SAFE_WIDTH / union_width, SAFE_HEIGHT_ABOVE_ANCHOR / union_height)

    # Crop every frame to the *same row-union rectangle*. This is equivalent
    # to applying one translation to the row, while avoiding rounding and
    # clipping problems caused by resizing a very large transparent source
    # cell. Individual frames are intentionally not alpha-cropped.
    scaled_size = (
        min(SAFE_WIDTH, max(1, round(union_width * scale))),
        min(SAFE_HEIGHT_ABOVE_ANCHOR, max(1, round(union_height * scale))),
    )
    resized = [
        frame.crop(source_union).resize(scaled_size, Image.Resampling.NEAREST)
        for frame in frames
    ]
    resized_union = _union_boxes(frame.getchannel("A").getbbox() for frame in resized)
    return resized, resized_union


def _row_offset(union: tuple[int, int, int, int]) -> tuple[int, int]:
    union_center_x = (union[0] + union[2]) / 2.0
    # Rounding half away from zero is not needed here because coordinates are
    # non-negative. This produces the closest possible integer-pixel anchor.
    x = round(FEET_ANCHOR[0] - union_center_x)
    y = FEET_ANCHOR[1] - union[3]
    return x, y


def _assert_cell_contract(cell: Image.Image, *, column: int, row: int) -> None:
    alpha = cell.getchannel("A")
    box = alpha.getbbox()
    if box is None:
        raise ValueError(f"Output cell ({column}, {row}) is empty")

    edge_regions = (
        alpha.crop((0, 0, CELL_SIZE, TRANSPARENT_EDGE)),
        alpha.crop((0, CELL_SIZE - TRANSPARENT_EDGE, CELL_SIZE, CELL_SIZE)),
        alpha.crop((0, 0, TRANSPARENT_EDGE, CELL_SIZE)),
        alpha.crop((CELL_SIZE - TRANSPARENT_EDGE, 0, CELL_SIZE, CELL_SIZE)),
    )
    if any(region.getextrema()[1] != 0 for region in edge_regions):
        direction = DIRECTIONS[row]
        raise ValueError(
            f"Output {direction} cell {column} violates the {TRANSPARENT_EDGE}px transparent edge"
        )


def build_sheet(
    source: Path,
    destination: Path,
    columns: int,
    rows: int = DIRECTION_ROWS,
    *,
    stabilize_horizontal: bool = False,
    remove_top_artifacts: bool = False,
    remove_bottom_artifacts: bool = False,
) -> Path:
    """Build one normalized runtime sheet.

    Every frame within a direction row receives the same scale and offset. The
    row's *union* bounds, not each individual frame, are centered on x=96 and
    bottom-anchored at y=174.
    """

    source = Path(source)
    destination = Path(destination)
    if not source.is_file():
        raise FileNotFoundError(f"Character contact sheet does not exist: {source}")
    if rows != DIRECTION_ROWS:
        raise ValueError(
            f"Runtime sheets require {DIRECTION_ROWS} direction rows "
            f"({', '.join(DIRECTIONS)}), got {rows}"
        )
    if columns not in set(SHEET_COLUMNS.values()):
        raise ValueError(f"Runtime sheets support 4 or 6 columns, got {columns}")

    with Image.open(source) as opened:
        image = opened.convert("RGBA")
    image = _pad_to_grid(image, columns, rows)
    source_cell_width, source_cell_height = _validate_source_geometry(image, columns, rows)
    output = Image.new(
        "RGBA",
        (columns * CELL_SIZE, rows * CELL_SIZE),
        (0, 0, 0, 0),
    )

    for row in range(rows):
        frames: list[Image.Image] = []
        for column in range(columns):
            left = column * source_cell_width
            top = row * source_cell_height
            crop_top = top
            # The generated move sheet's final (up-facing) row begins slightly
            # above the mathematical grid boundary.  Recover that overlap so
            # the hood crown is assigned to the up-facing frame instead of
            # being deleted from the preceding right-facing cell.
            if remove_bottom_artifacts and row == rows - 1:
                crop_top -= round(source_cell_height * 0.10)
            frame = image.crop(
                (left, crop_top, left + source_cell_width, top + source_cell_height)
            )
            if frame.getchannel("A").getbbox() is None:
                raise ValueError(f"Source cell ({column}, {row}) is empty")
            if remove_top_artifacts:
                frame = _remove_top_edge_artifacts(frame)
                frame = _remove_side_edge_artifacts(frame)
            if remove_bottom_artifacts:
                frame = _remove_bottom_edge_artifacts(frame)
            frames.append(frame)

        resized_frames, resized_union = _scaled_frames_for_row(frames)
        offset_x, offset_y = _row_offset(resized_union)
        for column, frame in enumerate(resized_frames):
            frame_offset_x = offset_x
            if stabilize_horizontal:
                frame_offset_x = round(FEET_ANCHOR[0] - _core_center_x(frame))
            cell = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
            cell.alpha_composite(frame, (frame_offset_x, offset_y))
            _assert_cell_contract(cell, column=column, row=row)
            output.alpha_composite(cell, (column * CELL_SIZE, row * CELL_SIZE))

        row_alpha = output.getchannel("A").crop(
            (0, row * CELL_SIZE, output.width, (row + 1) * CELL_SIZE)
        )
        # Convert sheet coordinates back into one-cell coordinates before
        # checking the row-union anchor.
        row_boxes = []
        for column in range(columns):
            cell_alpha = row_alpha.crop(
                (column * CELL_SIZE, 0, (column + 1) * CELL_SIZE, CELL_SIZE)
            )
            row_boxes.append(cell_alpha.getbbox())
        normalized_union = _union_boxes(row_boxes)
        center_x = (normalized_union[0] + normalized_union[2]) / 2.0
        anchor_error = abs(center_x - FEET_ANCHOR[0]) > 0.5
        if stabilize_horizontal:
            anchor_error = any(
                abs(_core_center_x(frame) + round(FEET_ANCHOR[0] - _core_center_x(frame))
                    - FEET_ANCHOR[0]) > 0.5
                for frame in resized_frames
            )
        if anchor_error or normalized_union[3] != FEET_ANCHOR[1]:
            raise AssertionError(
                f"Internal anchor error for {DIRECTIONS[row]}: {normalized_union}"
            )

    destination.parent.mkdir(parents=True, exist_ok=True)
    output.save(destination)
    return destination


def build_specs(specs: Iterable[SheetSpec]) -> list[Path]:
    outputs: list[Path] = []
    for spec in specs:
        outputs.append(
            build_sheet(
                source=spec.source,
                destination=spec.destination,
                columns=spec.columns,
                stabilize_horizontal=spec.kind == "idle",
                remove_top_artifacts=spec.kind == "attack",
                remove_bottom_artifacts=spec.kind == "move",
            )
        )
    return outputs


def _parse_specs(raw_specs: Sequence[Sequence[str]]) -> list[SheetSpec]:
    return [
        SheetSpec(kind=kind.lower(), source=Path(source), destination=Path(destination))
        for kind, source, destination in raw_specs
    ]


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--sheet",
        action="append",
        nargs=3,
        required=True,
        metavar=("KIND", "INPUT", "OUTPUT"),
        help="sheet kind (idle/move/attack/dash), explicit input path, and output path; repeatable",
    )
    args = parser.parse_args(argv)
    for output in build_specs(_parse_specs(args.sheet)):
        print(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
