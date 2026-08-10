from __future__ import annotations

import importlib.util
from pathlib import Path
import unittest

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "art" / "build_bac_natural_terrain.py"
SPEC = importlib.util.spec_from_file_location("build_bac_natural_terrain", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
BUILDER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BUILDER)


class BacNaturalTerrainAtlasTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.outputs = BUILDER.build()

    def test_all_atlases_have_fixed_cell_geometry(self) -> None:
        for path in self.outputs.values():
            with Image.open(path) as atlas:
                self.assertEqual((168, 84), atlas.size)
                self.assertEqual("RGBA", atlas.mode)

    def test_grass_is_fully_opaque(self) -> None:
        with Image.open(self.outputs["grass"]) as atlas:
            self.assertEqual((255, 255), atlas.getchannel("A").getextrema())

    def test_overlay_atlases_keep_transparent_backgrounds(self) -> None:
        for role in ("stone", "flora"):
            with Image.open(self.outputs[role]) as atlas:
                minimum, maximum = atlas.getchannel("A").getextrema()
                self.assertEqual(0, minimum)
                self.assertEqual(255, maximum)

    def test_grass_palette_stays_bright_and_natural(self) -> None:
        with Image.open(self.outputs["grass"]) as atlas:
            opaque = list(atlas.convert("RGB").getdata())
            average = tuple(sum(pixel[channel] for pixel in opaque) / len(opaque) for channel in range(3))
            self.assertGreater(average[1], average[0] * 1.35)
            self.assertGreater(average[1], average[2] * 1.55)
            self.assertGreater(average[1], 155)


if __name__ == "__main__":
    unittest.main()
