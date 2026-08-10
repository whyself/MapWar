from __future__ import annotations

import importlib.util
from pathlib import Path
import sys
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "art" / "build_poisoned_slime_assets.py"
SPEC = importlib.util.spec_from_file_location("build_poisoned_slime_assets", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
BUILDER = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = BUILDER
SPEC.loader.exec_module(BUILDER)

CHARACTERS = ROOT / "src" / "view" / "assets" / "characters"


class PoisonedSlimeAssetTest(unittest.TestCase):
    def test_tint_preserves_alpha_and_maps_every_visible_pixel_to_purple(self) -> None:
        samples = (
            (18, 210, 72, 255),
            (245, 248, 250, 190),
            (4, 7, 12, 80),
            (0, 0, 0, 0),
        )
        for sample in samples:
            with self.subTest(sample=sample):
                red, green, blue, alpha = BUILDER.tint_pixel(*sample)
                self.assertEqual(sample[3], alpha)
                if alpha:
                    self.assertGreater(red, green)
                    self.assertGreater(blue, green)

    def test_runtime_poison_sheets_match_source_geometry_and_are_fully_purple(self) -> None:
        for source_name in BUILDER.SOURCES:
            source_path = CHARACTERS / source_name
            poisoned_path = CHARACTERS / BUILDER.poisoned_name(source_name)
            with self.subTest(asset=poisoned_path.name):
                with Image.open(source_path).convert("RGBA") as source:
                    with Image.open(poisoned_path).convert("RGBA") as poisoned:
                        self.assertEqual(source.size, poisoned.size)
                        self.assertEqual(source.getchannel("A").tobytes(),
                                         poisoned.getchannel("A").tobytes())
                        visible = [pixel for pixel in poisoned.getdata() if pixel[3] > 0]
                        self.assertTrue(visible)
                        self.assertTrue(all(red > green and blue > green
                                            for red, green, blue, _ in visible))


if __name__ == "__main__":
    unittest.main()
