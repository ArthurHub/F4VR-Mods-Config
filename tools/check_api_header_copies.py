"""Fail when the two copies of the native API's client header differ.

Mods copy src/api/ModsConfigFO4Api.h as is, and the framework carries a copy of it for every mod built on the framework,
so the two are one header: an edit of one is copied to the other byte for byte.
"""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COPIES = (
    ROOT / "src" / "api" / "ModsConfigFO4Api.h",
    ROOT / "external" / "F4VR-CommonFramework" / "src" / "core" / "modsconfig" / "ModsConfigFO4Api.h",
)


def main() -> int:
    """Compare the copies' bytes, and name them when they differ."""
    first, second = (path.read_bytes() for path in COPIES)
    if first == second:
        return 0
    print(f"{COPIES[0].relative_to(ROOT)} and {COPIES[1].relative_to(ROOT)} differ: copy the one you edited over the other")
    return 1


if __name__ == "__main__":
    sys.exit(main())
