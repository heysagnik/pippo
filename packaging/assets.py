"""Draws the package's logos from assets/pippo.svg.

    pip install resvg-py==0.6.0
    python packaging/assets.py <output folder>
"""
import re
import sys
from pathlib import Path

import resvg_py

SOURCE = Path(__file__).resolve().parent.parent / "assets" / "pippo.svg"
# The dark tile's box in the source; the rest of its 1024 square is shadow.
TILE = "100 100 824 824"


def render(svg: str, width: int, height: int, mark: int, box: str) -> bytes:
    """The logo `mark` pixels wide, centred on a transparent width x height."""
    inner = re.sub(r"<svg\b[^>]*>", "", svg, count=1).rsplit("</svg>", 1)[0]
    page = (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">'
        f'<svg x="{(width - mark) / 2}" y="{(height - mark) / 2}" width="{mark}" height="{mark}" viewBox="{box}">'
        f"{inner}</svg></svg>"
    )
    return bytes(resvg_py.svg_to_bytes(svg_string=page))


def main(out: Path) -> None:
    svg = SOURCE.read_text(encoding="utf-8")
    out.mkdir(parents=True, exist_ok=True)

    def save(name: str, width: int, height: int, share: float, box: str = TILE) -> None:
        mark = round(min(width, height) * share)
        (out / f"{name}.png").write_bytes(render(svg, width, height, mark, box))

    # name, width, height at 100%, and how much of the shorter side the logo takes
    for name, width, height, share in (
        ("Square44x44Logo", 44, 44, 0.9),
        ("Square71x71Logo", 71, 71, 0.66),
        ("Square150x150Logo", 150, 150, 0.6),
        ("Wide310x150Logo", 310, 150, 0.6),
        ("Square310x310Logo", 310, 310, 0.6),
        ("StoreLogo", 50, 50, 1.0),
    ):
        for scale in (100, 125, 150, 200, 400):
            save(f"{name}.scale-{scale}", (width * scale + 50) // 100, (height * scale + 50) // 100, share)
    # Taskbar, Start's list and Explorer: the tile to the edges, no plate.
    for size in (16, 20, 24, 30, 32, 36, 40, 48, 60, 64, 72, 80, 96, 256):
        for form in ("", "_altform-unplated", "_altform-lightunplated"):
            save(f"Square44x44Logo.targetsize-{size}{form}", size, size, 1.0)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(Path(sys.argv[1]))