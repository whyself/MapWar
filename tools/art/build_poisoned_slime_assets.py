#!/usr/bin/env python3
"""Build purple-tinted poisoned slime strips while preserving source alpha."""

from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
CHARACTERS = ROOT / "src" / "view" / "assets" / "characters"
SOURCES = (
    "slime-enemy-move-strip-v2.png",
    "slime-enemy-move-down-strip-v3.png",
    "slime-enemy-move-up-strip-v3.png",
    "slime-enemy-attack-strip-v2.png",
    "slime-enemy-attack-down-strip-v3.png",
    "slime-enemy-attack-up-strip-v3.png",
)


def poisoned_name(source_name: str) -> str:
    return source_name.removesuffix(".png") + "-poison-v1.png"


def tint_pixel(red: int, green: int, blue: int, alpha: int) -> tuple[int, int, int, int]:
    if alpha == 0:
        return 0, 0, 0, 0
    luminance = (red * 54 + green * 183 + blue * 19) / (255 * 256)
    shadow = (45, 12, 74)
    highlight = (236, 184, 255)
    purple = tuple(round(shadow[i] + (highlight[i] - shadow[i]) * luminance)
                   for i in range(3))
    return *purple, alpha


def build(source_path: Path, output_path: Path) -> None:
    image = Image.open(source_path).convert("RGBA")
    image.putdata([tint_pixel(*pixel) for pixel in image.getdata()])
    image.save(output_path)


def main() -> int:
    for source_name in SOURCES:
        output = CHARACTERS / poisoned_name(source_name)
        build(CHARACTERS / source_name, output)
        print(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
