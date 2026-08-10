#!/usr/bin/env python3
"""Normalize MapWar effect contact sheets into stable runtime strips.

The blue flash-bomb is a separate six-frame object. All frames share one
union crop, scale, and translation so its changing silhouette never causes
frame-to-frame position jitter.
"""

from __future__ import annotations

import argparse
from pathlib import Path
from typing import Sequence

from PIL import Image


FRAME_COUNT = 6
CELL_SIZE = 192
ANCHOR = (96, 96)
TRANSPARENT_EDGE = 8
SAFE_SIZE = CELL_SIZE - TRANSPARENT_EDGE * 2


def _union_boxes(boxes: Sequence[tuple[int, int, int, int] | None]) -> tuple[int, int, int, int]:
    nonempty = [box for box in boxes if box is not None]
    if not nonempty:
        raise ValueError("The effect sequence contains no visible pixels")
    return (
        min(box[0] for box in nonempty),
        min(box[1] for box in nonempty),
        max(box[2] for box in nonempty),
        max(box[3] for box in nonempty),
    )


def pad_to_grid(image: Image.Image, columns: int, rows: int = 1) -> Image.Image:
    """Symmetrically add transparent pixels until a grid divides exactly."""

    if columns <= 0 or rows <= 0:
        raise ValueError("Grid dimensions must be positive")
    pad_width = (-image.width) % columns
    pad_height = (-image.height) % rows
    left = pad_width // 2
    right = pad_width - left
    top = pad_height // 2
    bottom = pad_height - top
    if pad_width == 0 and pad_height == 0:
        return image.copy()

    padded = Image.new(
        "RGBA",
        (image.width + pad_width, image.height + pad_height),
        (0, 0, 0, 0),
    )
    padded.alpha_composite(image.convert("RGBA"), (left, top))
    # Keep the asymmetry from an odd padding requirement to at most one pixel.
    assert abs(left - right) <= 1 and abs(top - bottom) <= 1
    return padded


def _validate_cell(cell: Image.Image, frame: int) -> None:
    alpha = cell.getchannel("A")
    if alpha.getbbox() is None:
        raise ValueError(f"Output effect frame {frame} is empty")
    edge = TRANSPARENT_EDGE
    borders = (
        alpha.crop((0, 0, CELL_SIZE, edge)),
        alpha.crop((0, CELL_SIZE - edge, CELL_SIZE, CELL_SIZE)),
        alpha.crop((0, 0, edge, CELL_SIZE)),
        alpha.crop((CELL_SIZE - edge, 0, CELL_SIZE, CELL_SIZE)),
    )
    if any(border.getextrema()[1] != 0 for border in borders):
        raise ValueError(
            f"Output effect frame {frame} violates the {TRANSPARENT_EDGE}px transparent edge"
        )


def build_effect_strip(
    source: Path,
    destination: Path,
    frame_count: int = FRAME_COUNT,
) -> Path:
    """Build a one-row effect strip with a shared sequence transform."""

    source = Path(source)
    destination = Path(destination)
    if not source.is_file():
        raise FileNotFoundError(f"Effect contact sheet does not exist: {source}")
    if frame_count != FRAME_COUNT:
        raise ValueError(f"The flash-bomb contract requires {FRAME_COUNT} frames")

    with Image.open(source) as opened:
        image = pad_to_grid(opened.convert("RGBA"), frame_count)

    source_cell_width = image.width // frame_count
    frames = [
        image.crop(
            (
                frame * source_cell_width,
                0,
                (frame + 1) * source_cell_width,
                image.height,
            )
        )
        for frame in range(frame_count)
    ]
    for index, frame in enumerate(frames):
        if frame.getchannel("A").getbbox() is None:
            raise ValueError(f"Source effect frame {index} is empty")

    sequence_union = _union_boxes(
        [frame.getchannel("A").getbbox() for frame in frames]
    )
    union_width = sequence_union[2] - sequence_union[0]
    union_height = sequence_union[3] - sequence_union[1]
    scale = min(SAFE_SIZE / union_width, SAFE_SIZE / union_height)
    scaled_size = (
        min(SAFE_SIZE, max(1, round(union_width * scale))),
        min(SAFE_SIZE, max(1, round(union_height * scale))),
    )
    normalized_frames = [
        frame.crop(sequence_union).resize(scaled_size, Image.Resampling.NEAREST)
        for frame in frames
    ]
    normalized_union = _union_boxes(
        [frame.getchannel("A").getbbox() for frame in normalized_frames]
    )
    union_center = (
        (normalized_union[0] + normalized_union[2]) / 2.0,
        (normalized_union[1] + normalized_union[3]) / 2.0,
    )
    offset = (
        round(ANCHOR[0] - union_center[0]),
        round(ANCHOR[1] - union_center[1]),
    )

    output = Image.new(
        "RGBA",
        (frame_count * CELL_SIZE, CELL_SIZE),
        (0, 0, 0, 0),
    )
    output_boxes: list[tuple[int, int, int, int] | None] = []
    for index, frame in enumerate(normalized_frames):
        cell = Image.new("RGBA", (CELL_SIZE, CELL_SIZE), (0, 0, 0, 0))
        cell.alpha_composite(frame, offset)
        _validate_cell(cell, index)
        output.alpha_composite(cell, (index * CELL_SIZE, 0))
        output_boxes.append(cell.getchannel("A").getbbox())

    output_union = _union_boxes(output_boxes)
    output_center = (
        (output_union[0] + output_union[2]) / 2.0,
        (output_union[1] + output_union[3]) / 2.0,
    )
    if any(abs(actual - expected) > 0.5 for actual, expected in zip(output_center, ANCHOR)):
        raise AssertionError(f"Internal center-anchor error: {output_union}")

    destination.parent.mkdir(parents=True, exist_ok=True)
    output.save(destination)
    return destination


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True, help="six-frame transparent source sheet")
    parser.add_argument("--output", type=Path, required=True, help="normalized runtime strip")
    args = parser.parse_args(argv)
    print(build_effect_strip(args.input, args.output))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
