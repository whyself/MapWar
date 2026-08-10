#!/usr/bin/env python3
"""Build the layered BAC natural battlefield atlases.

B = PixAdvent grass base, A = Cainos stone obstacles, C = Mochii flora.
Only the generated atlases are compiled into MapWar. Source packs stay under
art_reference/ and are intentionally kept out of the Qt resource bundle.
"""

from __future__ import annotations

from pathlib import Path
import colorsys

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
PACK_ROOT = ROOT / "art_reference" / "packs"
OUTPUT_ROOT = ROOT / "src" / "view" / "assets" / "map"

GRASS_SOURCE = (
    PACK_ROOT / "pixadvent" / "Grassland-tileset-basic-224x240.png"
)
STONE_SOURCE = PACK_ROOT / "cainos" / "Texture" / "TX Props.png"
FLORA_SOURCE = PACK_ROOT / "mochii" / "tilesetPlains.png"

LOGICAL_TILE = 42
SCALE = 1
CELL_SIZE = LOGICAL_TILE * SCALE
ATLAS_COLUMNS = 4
ATLAS_ROWS = 2
VARIANT_COUNT = ATLAS_COLUMNS * ATLAS_ROWS


def require_sources() -> None:
    missing = [
        path
        for path in (GRASS_SOURCE, STONE_SOURCE, FLORA_SOURCE)
        if not path.is_file()
    ]
    if missing:
        formatted = "\n".join(f"- {path}" for path in missing)
        raise FileNotFoundError(f"Missing downloaded source assets:\n{formatted}")


def crop_cell(image: Image.Image, column: int, row: int, size: int) -> Image.Image:
    left = column * size
    top = row * size
    return image.crop((left, top, left + size, top + size)).convert("RGBA")


def alpha_crop(image: Image.Image) -> Image.Image:
    alpha_box = image.getchannel("A").getbbox()
    if alpha_box is None:
        return Image.new("RGBA", (1, 1), (0, 0, 0, 0))
    return image.crop(alpha_box)


def atlas_from_tiles(tiles: list[Image.Image]) -> Image.Image:
    if len(tiles) != VARIANT_COUNT:
        raise ValueError(f"Expected {VARIANT_COUNT} variants, got {len(tiles)}")
    atlas = Image.new(
        "RGBA",
        (ATLAS_COLUMNS * CELL_SIZE, ATLAS_ROWS * CELL_SIZE),
        (0, 0, 0, 0),
    )
    for index, tile in enumerate(tiles):
        if tile.size != (CELL_SIZE, CELL_SIZE):
            raise ValueError(f"Variant {index} has invalid size {tile.size}")
        x = index % ATLAS_COLUMNS * CELL_SIZE
        y = index // ATLAS_COLUMNS * CELL_SIZE
        atlas.alpha_composite(tile, (x, y))
    return atlas


def upscale(logical: Image.Image) -> Image.Image:
    return logical.resize((CELL_SIZE, CELL_SIZE), Image.Resampling.NEAREST)


def recolour_grass(tile: Image.Image, lift: int) -> Image.Image:
    source_pixels = list(tile.getdata())
    source_mean = sum(
        red * 0.24 + green * 0.68 + blue * 0.08
        for red, green, blue, _ in source_pixels
    ) / len(source_pixels)
    seed = int(source_mean) + lift * 17
    pixels: list[tuple[int, int, int, int]] = []
    for y in range(LOGICAL_TILE):
        for x in range(LOGICAL_TILE):
            noise = ((x * 17 + y * 31 + seed) % 7) - 3
            pixels.append((120 + lift + noise, 200 + lift + noise, 84 + noise // 2, 255))
    result = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE))
    result.putdata(pixels)
    return result


def add_ground_detail(tile: Image.Image, variant: int) -> None:
    draw = ImageDraw.Draw(tile)
    dark = (73, 151, 61, 255)
    mid = (95, 178, 70, 255)
    light = (151, 219, 104, 255)
    patterns = (
        ((8, 10), (31, 24), (19, 35)),
        ((14, 31), (35, 8), (5, 20)),
        ((6, 23), (25, 7), (36, 31)),
        ((12, 12), (33, 33), (21, 25)),
        ((7, 34), (27, 18), (38, 7)),
        ((16, 8), (36, 27), (6, 30)),
        ((8, 17), (23, 35), (34, 12)),
        ((14, 27), (33, 13), (5, 7)),
    )
    for index, (x, y) in enumerate(patterns[variant]):
        colour = (light, dark, mid)[index % 3]
        draw.point((x, y), fill=colour)
        if (variant + index) % 2 == 0 and y > 1:
            draw.point((x + 1, y - 1), fill=colour)
        if index == 2 and y < LOGICAL_TILE - 2:
            draw.point((x - 1, y + 1), fill=dark)


def build_grass_tiles(source: Image.Image) -> list[Image.Image]:
    source_cells = ((0, 0), (1, 0), (2, 0), (3, 0))
    lifts = (1, 0, 1, 0, 0, 1, 0, 1)
    tiles: list[Image.Image] = []
    for variant, lift in enumerate(lifts):
        column, row = source_cells[variant % len(source_cells)]
        source_tile = crop_cell(source, column, row, 16)
        if variant >= len(source_cells):
            source_tile = source_tile.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        logical = recolour_grass(source_tile, lift)
        add_ground_detail(logical, variant)
        tiles.append(upscale(logical))
    return tiles


def warm_stone_colour(pixel: tuple[int, int, int, int]) -> tuple[int, int, int, int]:
    red, green, blue, alpha = pixel
    if alpha == 0:
        return (0, 0, 0, 0)
    luminance = (red * 0.27 + green * 0.64 + blue * 0.09) / 255.0
    shade = int(58 + luminance * 148)
    return (
        min(210, shade + 8),
        min(205, shade + 5),
        min(193, shade - 2),
        alpha,
    )


def recolour_rgba(image: Image.Image, converter) -> Image.Image:
    result = Image.new("RGBA", image.size)
    result.putdata([converter(pixel) for pixel in image.getdata()])
    return result


def fit_bottom_centre(sprite: Image.Image, target_width: int, target_height: int) -> Image.Image:
    sprite = alpha_crop(sprite)
    ratio = min(target_width / sprite.width, target_height / sprite.height)
    width = max(1, round(sprite.width * ratio))
    height = max(1, round(sprite.height * ratio))
    sprite = sprite.resize((width, height), Image.Resampling.NEAREST)
    canvas = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE), (0, 0, 0, 0))
    x = (LOGICAL_TILE - width) // 2
    y = LOGICAL_TILE - height - 3
    canvas.alpha_composite(sprite, (x, y))
    return canvas


def build_stone_tiles(source: Image.Image) -> list[Image.Image]:
    columns = (0, 1, 2, 3, 4, 5, 7, 9)
    target_sizes = ((24, 20), (28, 24), (34, 28), (34, 28), (38, 32), (38, 36), (30, 26), (38, 30))
    tiles: list[Image.Image] = []
    for variant, (column, (width, height)) in enumerate(zip(columns, target_sizes)):
        sprite = crop_cell(source, column, 15, 32)
        sprite = recolour_rgba(sprite, warm_stone_colour)
        logical = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE), (0, 0, 0, 0))
        shadow = Image.new("RGBA", logical.size, (0, 0, 0, 0))
        shadow_draw = ImageDraw.Draw(shadow)
        shadow_draw.ellipse((5, 31, 37, 40), fill=(41, 66, 38, 92))
        logical.alpha_composite(shadow)
        fitted = fit_bottom_centre(sprite, width, height)
        logical.alpha_composite(fitted)
        if variant in (4, 5, 7):
            draw = ImageDraw.Draw(logical)
            draw.line((12, 16, 17, 14), fill=(101, 147, 72, 210), width=1)
            draw.point((19, 15), fill=(127, 165, 83, 210))
        tiles.append(upscale(logical))
    return tiles


def naturalise_flora(pixel: tuple[int, int, int, int]) -> tuple[int, int, int, int]:
    red, green, blue, alpha = pixel
    if alpha == 0:
        return (0, 0, 0, 0)
    hue, lightness, saturation = colorsys.rgb_to_hls(red / 255, green / 255, blue / 255)
    if 0.20 <= hue <= 0.48 and green >= red:
        new_hue = 0.29
        new_lightness = max(0.27, min(0.68, lightness + 0.04))
        new_saturation = max(0.43, min(0.72, saturation))
        r, g, b = colorsys.hls_to_rgb(new_hue, new_lightness, new_saturation)
        return (round(r * 255), round(g * 255), round(b * 255), alpha)
    return (red, green, blue, alpha)


def flora_sprite(source: Image.Image, column: int, row: int, max_width: int, max_height: int) -> Image.Image:
    sprite = recolour_rgba(crop_cell(source, column, row, 16), naturalise_flora)
    return fit_bottom_centre(sprite, max_width, max_height)


def draw_tall_grass(canvas: Image.Image, seed: int, red_tips: bool = False) -> None:
    draw = ImageDraw.Draw(canvas)
    bases = (15, 18, 21, 24, 27)
    greens = ((46, 132, 55, 255), (69, 164, 65, 255), (105, 190, 78, 255))
    heights = (9, 13, 16, 12, 10)
    bends = (-2, -1, 0, 1, 2)
    for index, x in enumerate(bases):
        height = heights[(index + seed) % len(heights)]
        bend = bends[(index * 2 + seed) % len(bends)]
        colour = greens[(index + seed) % len(greens)]
        draw.line((x, 35, x + bend, 35 - height), fill=colour, width=1)
        draw.point((x + bend, 34 - height), fill=(154, 211, 101, 255))
        if index % 2 == 0:
            draw.line((x, 32, x - 2, 29), fill=(87, 176, 68, 235), width=1)
    draw.line((14, 35, 28, 35), fill=(39, 112, 48, 180), width=1)
    if red_tips:
        for x, y in ((17, 25), (22, 20), (27, 27)):
            draw.point((x, y), fill=(208, 57, 57, 255))
            draw.point((x + 1, y), fill=(245, 112, 88, 255))


def recolour_blue_flower_white(sprite: Image.Image) -> Image.Image:
    def convert(pixel: tuple[int, int, int, int]) -> tuple[int, int, int, int]:
        red, green, blue, alpha = naturalise_flora(pixel)
        if alpha and blue > red * 1.25 and blue > green * 1.05:
            brightness = max(202, min(247, int((red + green + blue) / 3 + 82)))
            return (brightness, brightness, min(255, brightness + 6), alpha)
        return (red, green, blue, alpha)

    return recolour_rgba(sprite, convert)


def build_flora_tiles(source: Image.Image) -> list[Image.Image]:
    tiles: list[Image.Image] = []

    tall_plain = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE), (0, 0, 0, 0))
    draw_tall_grass(tall_plain, 0)
    tiles.append(upscale(tall_plain))

    tall_red = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE), (0, 0, 0, 0))
    draw_tall_grass(tall_red, 2, red_tips=True)
    tiles.append(upscale(tall_red))

    berry = flora_sprite(source, 8, 4, 22, 18)
    tiles.append(upscale(berry))

    reeds = flora_sprite(source, 5, 11, 18, 20)
    tiles.append(upscale(reeds))

    pink = flora_sprite(source, 5, 5, 14, 13)
    tiles.append(upscale(pink))

    white_source = recolour_blue_flower_white(crop_cell(source, 6, 5, 16))
    white = fit_bottom_centre(white_source, 14, 13)
    tiles.append(upscale(white))

    yellow = flora_sprite(source, 6, 6, 14, 13)
    tiles.append(upscale(yellow))

    mixed = Image.new("RGBA", (LOGICAL_TILE, LOGICAL_TILE), (0, 0, 0, 0))
    draw_tall_grass(mixed, 4, red_tips=True)
    small_pink = alpha_crop(recolour_rgba(crop_cell(source, 5, 5, 16), naturalise_flora))
    ratio = min(9 / small_pink.width, 9 / small_pink.height)
    small_pink = small_pink.resize(
        (max(1, round(small_pink.width * ratio)), max(1, round(small_pink.height * ratio))),
        Image.Resampling.NEAREST,
    )
    mixed.alpha_composite(small_pink, (23, 28))
    tiles.append(upscale(mixed))

    return tiles


def build() -> dict[str, Path]:
    require_sources()
    grass_source = Image.open(GRASS_SOURCE).convert("RGBA")
    stone_source = Image.open(STONE_SOURCE).convert("RGBA")
    flora_source = Image.open(FLORA_SOURCE).convert("RGBA")

    outputs = {
        "grass": OUTPUT_ROOT / "terrain-natural-grass-atlas-v1.png",
        "stone": OUTPUT_ROOT / "terrain-natural-stone-atlas-v1.png",
        "flora": OUTPUT_ROOT / "terrain-natural-flora-atlas-v1.png",
    }
    OUTPUT_ROOT.mkdir(parents=True, exist_ok=True)
    atlas_from_tiles(build_grass_tiles(grass_source)).save(outputs["grass"])
    atlas_from_tiles(build_stone_tiles(stone_source)).save(outputs["stone"])
    atlas_from_tiles(build_flora_tiles(flora_source)).save(outputs["flora"])
    return outputs


if __name__ == "__main__":
    for role, path in build().items():
        print(f"{role}: {path}")
