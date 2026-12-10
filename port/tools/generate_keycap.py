#!/usr/bin/env python3
"""Draw a transparent menu keycap. Labels are outlined so exports need no installed font.

The keycap matches the menus: a square-cornered frame in the HUD's gold over a faint gold fill, with the key's name in
capitals in the menus' Conduit face, spaced as the menus space it. port_ui_hd_keycap_glyph (port/probe/extra/guide_ingame_ui.cpp) draws the same design at the
screen's resolution when HD Assets is on; these baked strikes are the fallback, and their widths lay out both.
"""
import argparse
from functools import lru_cache
from html import escape
from pathlib import Path

from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.ttLib import TTFont

FONT = Path(__file__).resolve().parents[1] / "data/fonts/halo3.otf"
# Shared with port_ui_hd_keycap_glyph: a 28 unit tall key, a 14 unit cap height, 6 units of padding each side, a
# frame of 1 unit, and a fill of the frame's color at 20%. The color shows as the HUD's gold, (234, 204, 103), on
# screen. The legend is kerned and tracked like the menus' Conduit text (k_port_hd_conduit_tracking, an em fraction).
HEIGHT = 28
CAP = 14
PADDING = 6
FRAME = 1
COLOR = "#edd778"
FILL_OPACITY = 0.2
TRACKING = 0.075


@lru_cache
def typeface():
    return TTFont(FONT)


def legend(label):
    """The name drawn on the key, from the binding's compact label."""
    return label.upper()


def keycap(label):
    text = legend(label)
    if not text.strip():
        raise ValueError("A keycap needs a visible legend")
    font = typeface()
    glyphs = font.getGlyphSet()
    cmap = font.getBestCmap()
    kerning = font["kern"].kernTables[0].kernTable if "kern" in font else {}
    tracking = TRACKING * font["head"].unitsPerEm
    paths = []
    left = float("inf")
    right = float("-inf")
    advance = 0
    previous = None
    for char in text:
        if ord(char) not in cmap:
            raise ValueError(f"Missing font outline for {char!r}")
        name = cmap[ord(char)]
        if previous:
            advance += kerning.get((previous, name), 0)
        previous = name
        glyph = glyphs[name]
        outline = SVGPathPen(glyphs)
        glyph.draw(outline)
        bounds = BoundsPen(glyphs)
        glyph.draw(bounds)
        if bounds.bounds:
            x0, _, x1, _ = bounds.bounds
            left, right = min(left, advance + x0), max(right, advance + x1)
            paths.append(f'<path transform="translate({advance})" d="{outline.getCommands()}"/>')
        advance += glyph.width + tracking
    scale = CAP / font["OS/2"].sCapHeight
    width = max(HEIGHT, round((right - left) * scale + 2 * PADDING))
    x = (width - (right + left) * scale) / 2
    # The cap height is centered on the key.
    baseline = (HEIGHT + CAP) / 2
    inset = FRAME / 2
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{HEIGHT}" viewBox="0 0 {width} {HEIGHT}">
  <title>{escape(label)} key</title>
  <rect x="{inset}" y="{inset}" width="{width - FRAME}" height="{HEIGHT - FRAME}" fill="{COLOR}" fill-opacity="{FILL_OPACITY}"
        stroke="{COLOR}" stroke-width="{FRAME}"/>
  <g fill="{COLOR}" transform="translate({x:.9f} {baseline}) scale({scale:.12f} {-scale:.12f})">
    {''.join(paths)}
  </g>
</svg>
'''


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("label", help="The displayed binding, e.g. Enter or F1")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.write_text(keycap(args.label), encoding="utf-8")
