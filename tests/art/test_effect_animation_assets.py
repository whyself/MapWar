from __future__ import annotations

import importlib.util
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from PIL import Image, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "art" / "build_effect_animation_assets.py"
SPEC = importlib.util.spec_from_file_location("build_effect_animation_assets", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
BUILDER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BUILDER)

SOURCE = (
    ROOT
    / "src"
    / "view"
    / "assets"
    / "effects"
    / "flash-bomb-object-transparent-master-v1.png"
)
RUNTIME = (
    ROOT
    / "src"
    / "view"
    / "assets"
    / "effects"
    / "flash-bomb-object-strip-v1.png"
)


def make_fixture(path: Path) -> None:
    """Make a deliberately non-divisible six-frame transparent sheet."""

    # Begin with a valid 6 x 72 grid, then remove symmetric outer padding so
    # the builder must restore five pixels (2 left, 3 right).
    cell_width = 72
    height = 83
    image = Image.new("RGBA", (BUILDER.FRAME_COUNT * cell_width, height), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    for frame in range(BUILDER.FRAME_COUNT):
        origin = frame * cell_width
        drift_x = (frame % 3 - 1) * 3
        drift_y = (frame % 2) * 2
        radius = 11 + frame * 2
        center_x = origin + cell_width // 2 + drift_x
        center_y = height // 2 + drift_y
        draw.ellipse(
            (
                center_x - radius,
                center_y - radius,
                center_x + radius,
                center_y + radius,
            ),
            fill=(95, 229, 255, 255),
        )
        draw.rectangle(
            (center_x - 2, center_y - radius - 4, center_x + 2, center_y - radius),
            fill=(234, 244, 250, 255),
        )
    image.crop((2, 0, image.width - 3, image.height)).save(path)


def assert_runtime_contract(test: unittest.TestCase, path: Path) -> None:
    with Image.open(path) as image:
        test.assertEqual("RGBA", image.mode)
        test.assertEqual((BUILDER.FRAME_COUNT * BUILDER.CELL_SIZE, BUILDER.CELL_SIZE), image.size)
        alpha = image.getchannel("A")
        boxes = []
        edge = BUILDER.TRANSPARENT_EDGE
        for frame in range(BUILDER.FRAME_COUNT):
            cell = alpha.crop(
                (
                    frame * BUILDER.CELL_SIZE,
                    0,
                    (frame + 1) * BUILDER.CELL_SIZE,
                    BUILDER.CELL_SIZE,
                )
            )
            box = cell.getbbox()
            test.assertIsNotNone(box, f"empty effect frame {frame}")
            boxes.append(box)
            test.assertEqual(0, cell.crop((0, 0, BUILDER.CELL_SIZE, edge)).getextrema()[1])
            test.assertEqual(
                0,
                cell.crop(
                    (0, BUILDER.CELL_SIZE - edge, BUILDER.CELL_SIZE, BUILDER.CELL_SIZE)
                ).getextrema()[1],
            )
            test.assertEqual(0, cell.crop((0, 0, edge, BUILDER.CELL_SIZE)).getextrema()[1])
            test.assertEqual(
                0,
                cell.crop(
                    (BUILDER.CELL_SIZE - edge, 0, BUILDER.CELL_SIZE, BUILDER.CELL_SIZE)
                ).getextrema()[1],
            )

        union = (
            min(box[0] for box in boxes if box is not None),
            min(box[1] for box in boxes if box is not None),
            max(box[2] for box in boxes if box is not None),
            max(box[3] for box in boxes if box is not None),
        )
        test.assertLessEqual(abs((union[0] + union[2]) / 2 - BUILDER.ANCHOR[0]), 0.5)
        test.assertLessEqual(abs((union[1] + union[3]) / 2 - BUILDER.ANCHOR[1]), 0.5)


class EffectAnimationAssetTest(unittest.TestCase):
    def test_symmetric_padding_makes_source_grid_divisible(self) -> None:
        image = Image.new("RGBA", (431, 82), (0, 0, 0, 0))
        padded = BUILDER.pad_to_grid(image, 6, 4)
        self.assertEqual((432, 84), padded.size)
        self.assertEqual(0, padded.width % 6)
        self.assertEqual(0, padded.height % 4)

    def test_fixture_build_is_stable_and_follows_runtime_contract(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source.png"
            first = root / "first.png"
            second = root / "second.png"
            make_fixture(source)

            BUILDER.build_effect_strip(source, first)
            BUILDER.build_effect_strip(source, second)

            assert_runtime_contract(self, first)
            self.assertEqual(first.read_bytes(), second.read_bytes())

    def test_cli_uses_explicit_input_and_output(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source.png"
            output = root / "runtime.png"
            make_fixture(source)
            result = BUILDER.main(["--input", str(source), "--output", str(output)])
            self.assertEqual(0, result)
            assert_runtime_contract(self, output)

    def test_flash_bomb_runtime_asset_is_strictly_valid_when_present(self) -> None:
        if RUNTIME.exists():
            assert_runtime_contract(self, RUNTIME)


if __name__ == "__main__":
    unittest.main()
