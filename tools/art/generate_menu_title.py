from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter, ImageFont


ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "src/view/assets/menu/menu-title-metallic-silver-v1.png"
WIDTH, HEIGHT = 1200, 280
LABEL_OUTPUT = ROOT / "src/view/assets/menu/labels"


def load_font(candidates: list[Path], size: int) -> ImageFont.FreeTypeFont:
    for candidate in candidates:
        if candidate.exists():
            return ImageFont.truetype(str(candidate), size=size)
    raise FileNotFoundError(f"No usable font found in: {candidates}")


def centered_position(draw: ImageDraw.ImageDraw, text: str, font: ImageFont.FreeTypeFont,
                      y: int, stroke_width: int = 0) -> tuple[int, int]:
    box = draw.textbbox((0, 0), text, font=font, stroke_width=stroke_width)
    return ((WIDTH - (box[2] - box[0])) // 2 - box[0], y - box[1])


def metallic_text(base: Image.Image, text: str, font: ImageFont.FreeTypeFont,
                  position: tuple[int, int], top: tuple[int, int, int],
                  bottom: tuple[int, int, int], outer_width: int,
                  inner_width: int) -> None:
    glow = Image.new("RGBA", base.size, (0, 0, 0, 0))
    glow_draw = ImageDraw.Draw(glow)
    glow_draw.text(position, text, font=font, fill=(95, 229, 255, 210),
                   stroke_width=outer_width + 4, stroke_fill=(95, 229, 255, 150))
    glow = glow.filter(ImageFilter.GaussianBlur(12))
    base.alpha_composite(glow)

    outline = Image.new("RGBA", base.size, (0, 0, 0, 0))
    outline_draw = ImageDraw.Draw(outline)
    outline_draw.text(position, text, font=font, fill=(205, 221, 232, 255),
                      stroke_width=outer_width, stroke_fill=(3, 11, 20, 255))
    outline_draw.text(position, text, font=font, fill=(205, 221, 232, 255),
                      stroke_width=inner_width, stroke_fill=(226, 239, 247, 255))
    base.alpha_composite(outline)

    mask = Image.new("L", base.size, 0)
    ImageDraw.Draw(mask).text(position, text, font=font, fill=255)
    gradient = Image.new("RGBA", base.size, (0, 0, 0, 0))
    gradient_pixels = gradient.load()
    for y in range(HEIGHT):
        ratio = y / max(1, HEIGHT - 1)
        color = tuple(round(top[i] * (1 - ratio) + bottom[i] * ratio) for i in range(3))
        for x in range(WIDTH):
            gradient_pixels[x, y] = (*color, 255)
    base.alpha_composite(Image.composite(gradient, Image.new("RGBA", base.size), mask))


def optically_center(image: Image.Image, alpha_threshold: int = 96) -> Image.Image:
    """Center the visible solid glyphs, ignoring the softer outer glow."""
    alpha = image.getchannel("A")
    solid = alpha.point(lambda value: 255 if value >= alpha_threshold else 0)
    bounds = solid.getbbox()
    if bounds is None:
        return image

    left, top, right, bottom = bounds
    offset_x = round(image.width / 2 - (left + right) / 2)
    offset_y = round(image.height / 2 - (top + bottom) / 2)
    centered = Image.new("RGBA", image.size, (0, 0, 0, 0))
    centered.alpha_composite(image, (offset_x, offset_y))
    return centered


def main() -> None:
    global WIDTH, HEIGHT

    windows_fonts = Path("C:/Windows/Fonts")
    bundled_chinese = ROOT / "src/view/assets/fonts/NotoSansSC-VF.ttf"
    latin_font = load_font(
        [windows_fonts / "bahnschrift.ttf", windows_fonts / "msyhbd.ttc"], 126
    )
    chinese_font = load_font(
        [bundled_chinese, windows_fonts / "msyhbd.ttc", windows_fonts / "msyh.ttc"], 48
    )

    image = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    title_position = centered_position(draw, "MAPWAR", latin_font, 14, stroke_width=12)
    subtitle_position = centered_position(draw, "作 战 大 厅", chinese_font, 184, stroke_width=6)

    metallic_text(image, "MAPWAR", latin_font, title_position,
                  (255, 255, 255), (119, 151, 171), 12, 3)
    metallic_text(image, "作 战 大 厅", chinese_font, subtitle_position,
                  (247, 252, 255), (151, 180, 197), 7, 2)

    decoration = ImageDraw.Draw(image)
    subtitle_box = decoration.textbbox(subtitle_position, "作 战 大 厅", font=chinese_font)
    center_y = (subtitle_box[1] + subtitle_box[3]) // 2
    decoration.line((150, center_y, subtitle_box[0] - 28, center_y),
                    fill=(95, 229, 255, 190), width=3)
    decoration.line((subtitle_box[2] + 28, center_y, WIDTH - 150, center_y),
                    fill=(95, 229, 255, 190), width=3)
    decoration.ellipse((139, center_y - 5, 149, center_y + 5), fill=(234, 244, 250, 230))
    decoration.ellipse((WIDTH - 149, center_y - 5, WIDTH - 139, center_y + 5),
                       fill=(234, 244, 250, 230))

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    image.save(OUTPUT, optimize=True)
    print(OUTPUT)

    labels = {
        "menu-label-start-v1.png": ("开始作战", True, 520, 52),
        "menu-label-difficulty-v1.png": ("难度设置", False, 520, 56),
        "menu-label-media-v1.png": ("媒体设置", False, 520, 56),
        "menu-label-records-v1.png": ("战绩记录", False, 520, 56),
        "menu-label-exit-v1.png": ("退出游戏", False, 520, 56),
        "menu-label-back-v1.png": ("返回", False, 200, 52),
    }
    LABEL_OUTPUT.mkdir(parents=True, exist_ok=True)
    original_size = (WIDTH, HEIGHT)
    WIDTH, HEIGHT = 520, 92
    try:
        for filename, (label_text, primary, canvas_width, font_size) in labels.items():
            WIDTH = canvas_width
            current_font = load_font(
                [bundled_chinese, windows_fonts / "msyhbd.ttc", windows_fonts / "msyh.ttc"],
                font_size,
            )
            label_image = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
            label_draw = ImageDraw.Draw(label_image)
            label_position = centered_position(label_draw, label_text, current_font, 12,
                                               stroke_width=6)
            metallic_text(
                label_image, label_text, current_font, label_position,
                (255, 255, 255), (112, 153, 175) if primary else (135, 158, 174),
                6, 2,
            )
            label_image = optically_center(label_image)
            path = LABEL_OUTPUT / filename
            label_image.save(path, optimize=True)
            print(path)
    finally:
        WIDTH, HEIGHT = original_size


if __name__ == "__main__":
    main()
