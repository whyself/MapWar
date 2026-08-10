from __future__ import annotations

import importlib.util
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "art" / "build_ai_natural_terrain.py"
SPEC = importlib.util.spec_from_file_location("build_ai_natural_terrain", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
BUILDER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BUILDER)


class AiNaturalTerrainAtlasTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.outputs = BUILDER.build()

    def test_each_runtime_asset_is_one_native_tile(self) -> None:
        self.assertEqual({"grass", "split_rock", "boulder_cluster"}, set(self.outputs))
        for path in self.outputs.values():
            with Image.open(path) as image:
                self.assertEqual((42, 42), image.size)
                self.assertEqual("RGB", image.mode)

    def test_walkable_grass_is_bright_green(self) -> None:
        with Image.open(self.outputs["grass"]) as grass:
            pixels = list(grass.getdata())
            average = tuple(sum(pixel[c] for pixel in pixels) / len(pixels) for c in range(3))
            self.assertGreater(average[1], average[0] * 1.25)
            self.assertGreater(average[1], average[2] * 1.65)
            self.assertGreater(average[1], 155)

    def test_stone_cells_differ_from_plain_grass(self) -> None:
        with Image.open(self.outputs["grass"]) as grass:
            for role in ("split_rock", "boulder_cluster"):
                with Image.open(self.outputs[role]) as stone:
                    differing = sum(a != b for a, b in zip(grass.getdata(), stone.getdata()))
                    self.assertGreater(differing, 250)


if __name__ == "__main__":
    unittest.main()
