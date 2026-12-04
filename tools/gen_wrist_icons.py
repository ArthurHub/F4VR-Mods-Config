"""Writes the mod's own icons of the wrist buttons, Cancel and Done, beside Restore's and Exit's, which are the framework's.

    python tools/gen_wrist_icons.py

Cancel and Done end Adjust in world: an X, and a check. They are drawn as the framework's vrui icons are, as Exit's:
white strokes about 6 px wide, in the middle of a 140 x 100 texture of uncompressed 32-bit pixels with no mipmaps, and
its alpha is the coverage of its edges.

The files are checked in under the mod's Textures folder. Run this again to change an icon.
"""

import math
from pathlib import Path

from gen_config_spec_showcase_textures import dds

OUTPUT = Path(__file__).resolve().parent.parent / "data/mod-vr/Textures/ModsConfigFO4VR/vrui"

WIDTH = 140
HEIGHT = 100
STROKE = 6.0

# samples of a pixel on each axis, for the coverage of its edges
SAMPLES = 4


def near_segment(x, y, ax, ay, bx, by, half):
    """Whether a point is within a distance of a segment, so a line with round ends."""
    dx, dy = bx - ax, by - ay
    t = max(0.0, min(1.0, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
    return math.hypot(x - (ax + t * dx), y - (ay + t * dy)) <= half


def cancel(x, y):
    """Whether a point is on the Cancel icon: an X, as tall as the texture leaves room for, as Exit's icon is."""
    half = STROKE / 2
    return near_segment(x, y, 30.0, 10.0, 110.0, 90.0, half) or near_segment(x, y, 110.0, 10.0, 30.0, 90.0, half)


def done(x, y):
    """Whether a point is on the Done icon: a check, as tall as the texture leaves room for, as Exit's icon is."""
    half = STROKE / 2
    return near_segment(x, y, 22.0, 52.0, 56.0, 86.0, half) or near_segment(x, y, 56.0, 86.0, 118.0, 12.0, half)


def icon(shape):
    """The pixels of an icon, white, with the coverage of the shape as their alpha."""

    def pixel(x, y):
        covered = sum(
            shape(x + (i + 0.5) / SAMPLES, y + (j + 0.5) / SAMPLES) for i in range(SAMPLES) for j in range(SAMPLES)
        )
        alpha = round(255 * covered / (SAMPLES * SAMPLES))
        return (255, 255, 255, alpha) if alpha else (0, 0, 0, 0)

    return pixel


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for name, shape in (("cancel.dds", cancel), ("done.dds", done)):
        path = OUTPUT / name
        path.write_bytes(dds(WIDTH, HEIGHT, icon(shape)))
        print(f"Wrote {path}")


if __name__ == "__main__":
    main()
