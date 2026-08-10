#!/usr/bin/env python3
"""Remove two detached contact-sheet pixels from the horizontal slime attack.

The source strip is otherwise kept byte-for-byte in geometry and color. The
small islands only occur in the stretched transition frames and become a
right-side protrusion when the left-facing frame is mirrored at runtime.
"""

from __future__ import annotations

from collections import deque
from pathlib import Path

from PIL import Image


ROOT = Path(__file__).resolve().parents[2]
CHARACTERS = ROOT / "src" / "view" / "assets" / "characters"
SOURCE_NAMES = ("slime-enemy-attack-strip-v2.png",)


def _components(alpha: Image.Image) -> list[tuple[list[tuple[int, int]], tuple[int, int, int, int]]]:
    pixels = alpha.load()
    width, height = alpha.size
    seen: set[tuple[int, int]] = set()
    result = []
    for y in range(height):
        for x in range(width):
            if pixels[x, y] < 24 or (x, y) in seen:
                continue
            queue = deque([(x, y)])
            seen.add((x, y))
            points: list[tuple[int, int]] = []
            while queue:
                point_x, point_y = queue.popleft()
                points.append((point_x, point_y))
                for offset_y in (-1, 0, 1):
                    for offset_x in (-1, 0, 1):
                        next_x = point_x + offset_x
                        next_y = point_y + offset_y
                        point = (next_x, next_y)
                        if (0 <= next_x < width and 0 <= next_y < height
                                and point not in seen and pixels[next_x, next_y] >= 24):
                            seen.add(point)
                            queue.append(point)
            xs = [point[0] for point in points]
            ys = [point[1] for point in points]
            result.append((points, (min(xs), min(ys), max(xs) + 1, max(ys) + 1)))
    return result


def repair(path: Path) -> Path:
    image = Image.open(path).convert("RGBA")
    for frame_index in (3, 4):
        frame_box = (frame_index * 160, 0, (frame_index + 1) * 160, image.height)
        frame = image.crop(frame_box)
        components = _components(frame.getchannel("A"))
        if not components:
            continue
        largest = max(len(points) for points, _ in components)
        alpha = frame.getchannel("A")
        pixels = alpha.load()
        for points, box in components:
            detached = (box[0] <= 26 and box[2] <= 28
                        and len(points) < largest * 0.03)
            if not detached:
                continue
            for x, y in points:
                pixels[x, y] = 0
        frame.putalpha(alpha)
        image.paste(frame, (frame_box[0], 0))
    image.save(path)
    return path


def main() -> int:
    for name in SOURCE_NAMES:
        print(repair(CHARACTERS / name))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
