from __future__ import annotations

import importlib.util
from pathlib import Path
from tempfile import TemporaryDirectory
import sys
import unittest

from PIL import Image, ImageChops, ImageDraw


ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "art" / "build_character_animation_assets.py"
SPEC = importlib.util.spec_from_file_location("build_character_animation_assets", SCRIPT)
assert SPEC is not None and SPEC.loader is not None
BUILDER = importlib.util.module_from_spec(SPEC)
sys.modules[SPEC.name] = BUILDER
SPEC.loader.exec_module(BUILDER)

ASSET_DIR = ROOT / "src" / "view" / "assets" / "characters"
RUNTIME_SHEETS = {
    "hero-idle-4dir-v2.png": 4,
    "hero-move-4dir-v2.png": 6,
    "hero-attack-4dir-v3.png": 6,
    "hero-dash-4dir-v4.png": 6,
    "slime-reanimated-move-4dir-v3.png": 6,
    "slime-reanimated-attack-4dir-v4.png": 6,
}


def make_fixture(path: Path, columns: int) -> None:
    """Create poses with deliberate per-frame drift to detect recentering."""

    cell_width = 72
    cell_height = 80
    image = Image.new(
        "RGBA",
        (columns * cell_width, len(BUILDER.DIRECTIONS) * cell_height),
        (0, 0, 0, 0),
    )
    draw = ImageDraw.Draw(image)
    for row in range(len(BUILDER.DIRECTIONS)):
        for column in range(columns):
            origin_x = column * cell_width
            origin_y = row * cell_height
            drift = (column % 3 - 1) * 4
            # Vary direction silhouettes as well as individual poses.
            width = 24 + row * 3
            top = 19 - row
            left = origin_x + 36 - width // 2 + drift
            right = left + width
            bottom = origin_y + 67
            draw.rectangle(
                (left, origin_y + top, right, bottom),
                fill=(16 + row * 20, 120, 220, 255),
            )
            # A small asymmetric blade/arm makes horizontal drift observable.
            draw.rectangle(
                (right + 1, origin_y + 37, right + 7, origin_y + 42),
                fill=(230, 244, 250, 255),
            )
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path)


def assert_sheet_contract(
    test: unittest.TestCase,
    path: Path,
    columns: int,
    *,
    stabilized_horizontal: bool = False,
    core_center_tolerance: float = 0.5,
) -> None:
    with Image.open(path) as opened:
        image = opened.convert("RGBA")
        test.assertEqual("RGBA", opened.mode)
        test.assertEqual(
            (columns * BUILDER.CELL_SIZE, len(BUILDER.DIRECTIONS) * BUILDER.CELL_SIZE),
            opened.size,
        )
        alpha = image.getchannel("A")
        for row in range(len(BUILDER.DIRECTIONS)):
            boxes = []
            for column in range(columns):
                cell = alpha.crop(
                    (
                        column * BUILDER.CELL_SIZE,
                        row * BUILDER.CELL_SIZE,
                        (column + 1) * BUILDER.CELL_SIZE,
                        (row + 1) * BUILDER.CELL_SIZE,
                    )
                )
                box = cell.getbbox()
                test.assertIsNotNone(box, f"empty cell ({column}, {row}) in {path.name}")
                boxes.append(box)
                edge = BUILDER.TRANSPARENT_EDGE
                test.assertEqual(0, cell.crop((0, 0, BUILDER.CELL_SIZE, edge)).getextrema()[1])
                test.assertEqual(
                    0,
                    cell.crop(
                        (0, BUILDER.CELL_SIZE - edge, BUILDER.CELL_SIZE, BUILDER.CELL_SIZE)
                    ).getextrema()[1],
                )
                if stabilized_horizontal:
                    rgba_cell = image.crop(
                        (
                            column * BUILDER.CELL_SIZE,
                            row * BUILDER.CELL_SIZE,
                            (column + 1) * BUILDER.CELL_SIZE,
                            (row + 1) * BUILDER.CELL_SIZE,
                        )
                    )
                    test.assertLessEqual(
                        abs(BUILDER._core_center_x(rgba_cell) - BUILDER.FEET_ANCHOR[0]),
                        core_center_tolerance,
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
            if not stabilized_horizontal:
                test.assertLessEqual(
                    abs((union[0] + union[2]) / 2 - BUILDER.FEET_ANCHOR[0]), 0.5
                )
            test.assertEqual(BUILDER.FEET_ANCHOR[1], union[3])


class CharacterAnimationAssetBuilderTest(unittest.TestCase):
    def test_builder_symmetrically_pads_non_divisible_generated_sheet(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            divisible = root / "divisible.png"
            source = root / "non-divisible.png"
            output = root / "output.png"
            make_fixture(divisible, 4)
            with Image.open(divisible) as image:
                image.crop((1, 1, image.width - 1, image.height - 1)).save(source)

            BUILDER.build_sheet(source, output, 4)

            assert_sheet_contract(self, output, 4)

    def test_builder_normalizes_idle_and_action_fixtures(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            for kind, columns in (("idle", 4), ("move", 6)):
                with self.subTest(kind=kind):
                    source = root / f"{kind}-source.png"
                    output = root / f"{kind}-runtime.png"
                    make_fixture(source, columns)
                    result = BUILDER.build_sheet(source, output, columns)
                    self.assertEqual(output, result)
                    assert_sheet_contract(self, output, columns)

    def test_row_transform_preserves_deliberate_pose_drift(self) -> None:
        with TemporaryDirectory() as temporary:
            source = Path(temporary) / "source.png"
            output = Path(temporary) / "output.png"
            make_fixture(source, 4)
            BUILDER.build_sheet(source, output, 4)

            with Image.open(output) as image:
                alpha = image.getchannel("A")
                centers = []
                for column in range(3):
                    box = alpha.crop(
                        (
                            column * BUILDER.CELL_SIZE,
                            0,
                            (column + 1) * BUILDER.CELL_SIZE,
                            BUILDER.CELL_SIZE,
                        )
                    ).getbbox()
                    assert box is not None
                    centers.append((box[0] + box[2]) / 2)
                self.assertLess(centers[0], centers[1])
                self.assertLess(centers[1], centers[2])

    def test_repeatable_cli_processes_multiple_explicit_sheets(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            idle_source = root / "idle-source.png"
            move_source = root / "move-source.png"
            idle_output = root / "idle-output.png"
            move_output = root / "move-output.png"
            make_fixture(idle_source, 4)
            make_fixture(move_source, 6)

            exit_code = BUILDER.main(
                [
                    "--sheet", "idle", str(idle_source), str(idle_output),
                    "--sheet", "move", str(move_source), str(move_output),
                ]
            )

            self.assertEqual(0, exit_code)
            assert_sheet_contract(self, idle_output, 4, stabilized_horizontal=True)
            assert_sheet_contract(self, move_output, 6)

    def test_attack_cleanup_removes_only_small_top_edge_leaks(self) -> None:
        frame = Image.new("RGBA", (72, 80), (0, 0, 0, 0))
        draw = ImageDraw.Draw(frame)
        draw.rectangle((24, 19, 48, 68), fill=(40, 120, 220, 255))
        # Simulate boots from the previous contact-sheet row leaking into the
        # top edge of this frame.
        draw.rectangle((8, 0, 14, 5), fill=(8, 12, 20, 255))

        cleaned = BUILDER._remove_top_edge_artifacts(frame)

        self.assertEqual((24, 19, 49, 69), cleaned.getchannel("A").getbbox())

    def test_attack_cleanup_removes_clipped_side_islands(self) -> None:
        frame = Image.new("RGBA", (72, 80), (0, 0, 0, 0))
        draw = ImageDraw.Draw(frame)
        draw.rectangle((24, 19, 48, 68), fill=(40, 120, 220, 255))
        draw.polygon([(66, 36), (71, 39), (66, 42)], fill=(220, 230, 235, 255))

        cleaned = BUILDER._remove_side_edge_artifacts(frame)

        self.assertEqual((24, 19, 49, 69), cleaned.getchannel("A").getbbox())

    def test_reanimated_cleanup_removes_small_components_from_previous_row(self) -> None:
        frame = Image.new("RGBA", (72, 80), (0, 0, 0, 0))
        draw = ImageDraw.Draw(frame)
        draw.rectangle((18, 24, 52, 68), fill=(120, 180, 240, 255))
        draw.rectangle((32, 0, 40, 5), fill=(220, 240, 255, 255))

        cleaned = BUILDER._remove_top_edge_artifacts(frame)

        self.assertEqual((18, 24, 53, 69), cleaned.getchannel("A").getbbox())

    def test_move_cleanup_removes_next_row_fragments_at_bottom(self) -> None:
        frame = Image.new("RGBA", (72, 80), (0, 0, 0, 0))
        draw = ImageDraw.Draw(frame)
        draw.rectangle((24, 10, 48, 60), fill=(40, 120, 220, 255))
        draw.rectangle((31, 74, 39, 79), fill=(8, 12, 20, 255))

        cleaned = BUILDER._remove_bottom_edge_artifacts(frame)

        self.assertEqual((24, 10, 49, 61), cleaned.getchannel("A").getbbox())

    def test_move_builder_recovers_final_row_content_above_grid_boundary(self) -> None:
        with TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "move-source.png"
            output = root / "move-output.png"
            make_fixture(source, 6)
            with Image.open(source).convert("RGBA") as image:
                draw = ImageDraw.Draw(image)
                boundary = 3 * 80
                for column in range(6):
                    center = column * 72 + 36
                    # Hood crown crosses eight pixels into the preceding row.
                    draw.rectangle(
                        (center - 5, boundary - 8, center + 5, boundary + 4),
                        fill=(18, 38, 72, 255),
                    )
                image.save(source)

            BUILDER.build_specs([BUILDER.SheetSpec("move", source, output)])

            with Image.open(output).convert("RGBA") as image:
                for column in range(6):
                    cell = image.crop((column * 192, 3 * 192,
                                       (column + 1) * 192, 4 * 192))
                    self.assertIsNotNone(cell.getchannel("A").getbbox())

    def test_runtime_assets_follow_contract_when_present(self) -> None:
        """Missing future assets are allowed; an existing runtime asset is not."""

        for name, columns in RUNTIME_SHEETS.items():
            path = ASSET_DIR / name
            if not path.exists():
                continue
            with self.subTest(asset=name):
                assert_sheet_contract(
                    self,
                    path,
                    columns,
                    stabilized_horizontal=name in {
                        "hero-idle-4dir-v2.png",
                        "slime-reanimated-move-4dir-v3.png",
                        "slime-reanimated-attack-4dir-v4.png",
                    },
                    core_center_tolerance=(
                        1.5 if name.startswith("slime-reanimated-") else 0.5
                    ),
                )

    def test_reanimated_runtime_versions_are_present(self) -> None:
        for name in (
            "slime-reanimated-move-4dir-v3.png",
            "slime-reanimated-attack-4dir-v4.png",
        ):
            self.assertTrue((ASSET_DIR / name).is_file(), name)

    def test_reanimated_frames_keep_a_stable_feet_anchor(self) -> None:
        for name in (
            "slime-reanimated-move-4dir-v3.png",
            "slime-reanimated-attack-4dir-v4.png",
        ):
            with Image.open(ASSET_DIR / name).convert("RGBA") as image:
                for row in range(len(BUILDER.DIRECTIONS)):
                    for column in range(6):
                        cell = image.crop(
                            (column * BUILDER.CELL_SIZE, row * BUILDER.CELL_SIZE,
                             (column + 1) * BUILDER.CELL_SIZE,
                             (row + 1) * BUILDER.CELL_SIZE)
                        )
                        box = cell.getchannel("A").getbbox()
                        self.assertIsNotNone(box)
                        self.assertLessEqual(abs(box[3] - BUILDER.FEET_ANCHOR[1]), 1)
                        self.assertLessEqual(
                            abs(BUILDER._core_center_x(cell) - BUILDER.FEET_ANCHOR[0]),
                            1.5,
                        )

    def test_runtime_animation_frames_are_not_visual_duplicates(self) -> None:
        for name, columns in RUNTIME_SHEETS.items():
            path = ASSET_DIR / name
            if not path.exists():
                continue
            with Image.open(path).convert("RGBA") as image, self.subTest(asset=name):
                for row in range(len(BUILDER.DIRECTIONS)):
                    for column in range(columns - 1):
                        first = image.crop(
                            (column * BUILDER.CELL_SIZE, row * BUILDER.CELL_SIZE,
                             (column + 1) * BUILDER.CELL_SIZE,
                             (row + 1) * BUILDER.CELL_SIZE)
                        )
                        second = image.crop(
                            ((column + 1) * BUILDER.CELL_SIZE, row * BUILDER.CELL_SIZE,
                             (column + 2) * BUILDER.CELL_SIZE,
                             (row + 1) * BUILDER.CELL_SIZE)
                        )
                        changed_pixels = sum(
                            pixel != (0, 0, 0, 0)
                            for pixel in ImageChops.difference(first, second).getdata()
                        )
                        self.assertGreater(
                            changed_pixels,
                            500,
                            f"duplicate-looking frames {column}/{column + 1} "
                            f"in row {row} of {name}",
                        )


if __name__ == "__main__":
    unittest.main()
