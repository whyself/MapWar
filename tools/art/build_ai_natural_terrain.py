#!/usr/bin/env python3
"""Convert the high-resolution AI meadow master into a seamless 42 px atlas."""

from __future__ import annotations

from pathlib import Path
from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "art_reference" / "ai" / "terrain-natural-master-v2.png"
OUTPUT_ROOT = ROOT / "src" / "view" / "assets" / "map"
OUTPUTS = {
    "grass": OUTPUT_ROOT / "terrain-ai-grass-v2.png",
    "split_rock": OUTPUT_ROOT / "obstacle-ai-split-rock-v2.png",
    "boulder_cluster": OUTPUT_ROOT / "obstacle-ai-boulder-cluster-v2.png",
}

SOURCE_GRID = 4
CELL = 42
SAFE_INSET = 10
STONE_CELLS = ((1, 2), (2, 2))


def cell_bounds(length: int, index: int) -> tuple[int, int]:
    return (
        round(index * length / SOURCE_GRID),
        round((index + 1) * length / SOURCE_GRID),
    )


def crop_cell(master: Image.Image, column: int, row: int) -> Image.Image:
    left, right = cell_bounds(master.width, column)
    top, bottom = cell_bounds(master.height, row)
    crop = master.crop(
        (
            left + SAFE_INSET,
            top + SAFE_INSET,
            right - SAFE_INSET,
            bottom - SAFE_INSET,
        )
    )
    return crop.resize((CELL, CELL), Image.Resampling.LANCZOS).convert("RGB")


def place_stone_on_shared_grass(stone_tile: Image.Image, grass_tile: Image.Image) -> Image.Image:
    result = Image.new("RGB", stone_tile.size)
    pixels: list[tuple[int, int, int]] = []
    for stone_pixel, grass_pixel in zip(stone_tile.getdata(), grass_tile.getdata()):
        red, green, blue = stone_pixel
        reads_as_grass = green > red * 1.22 and green > blue * 1.45
        pixels.append(grass_pixel if reads_as_grass else stone_pixel)
    result.putdata(pixels)
    return result


def build() -> dict[str, Path]:
    if not SOURCE.is_file():
        raise FileNotFoundError(f"Missing AI terrain master: {SOURCE}")

    master = Image.open(SOURCE).convert("RGB")
    grass_tile = crop_cell(master, 0, 0)
    stone_tiles = [
        place_stone_on_shared_grass(crop_cell(master, column, row), grass_tile)
        for column, row in STONE_CELLS
    ]
    OUTPUT_ROOT.mkdir(parents=True, exist_ok=True)
    grass_tile.save(OUTPUTS["grass"], optimize=True)
    stone_tiles[0].save(OUTPUTS["split_rock"], optimize=True)
    stone_tiles[1].save(OUTPUTS["boulder_cluster"], optimize=True)
    return OUTPUTS


if __name__ == "__main__":
    for role, path in build().items():
        print(f"{role}: {path}")
