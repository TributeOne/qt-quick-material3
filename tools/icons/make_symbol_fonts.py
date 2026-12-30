#!/usr/bin/env -S uv run --script
# SPDX-License-Identifier: BSD-3-Clause
# /// script
# requires-python = ">=3.10"
# dependencies = ["fonttools==4.69.1", "skia-pathops==0.9.2"]
# ///
"""Makes the two font files of Material Symbols Rounded from the upstream variable font.

    make_symbol_fonts.py <variable font>            write the two files
    make_symbol_fonts.py --check <variable font>    fail if they are not what a run writes

<variable font> is MaterialSymbolsRounded[FILL,GRAD,opsz,wght].ttf at the pin in
cmake/SourcePin.cmake, which is not in the repository (15 MB). See README.md.

What changes: the axes are set (weight 400, grade 0, optical size 24, the fill 0 in one file
and 1 in the other), overlapping contours are united, since Qt draws text with distance
fields, in which contours that overlap leave holes, the ligatures are left out, the lines are
one em high as those of the other icon fonts, and each file has a name of its own, by which
Qt tells their glyphs apart.
"""

import argparse
import hashlib
import io
import pathlib
import sys

from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.ttLib.removeOverlaps import removeOverlaps
from fontTools.varLib import instancer

import gen_icons

FILES = {
    "MaterialSymbolsRounded-Outline.ttf": ("Outline", 0),
    "MaterialSymbolsRounded-Filled.ttf": ("Filled", 1),
}


def make(data, word, fill):
    font = TTFont(io.BytesIO(data), recalcTimestamp=False)
    options = subset.Options()
    options.layout_features = []
    options.glyph_names = False
    options.notdef_outline = True
    options.recalc_timestamp = False
    subsetter = subset.Subsetter(options)
    subsetter.populate(unicodes=list(font.getBestCmap()))
    subsetter.subset(font)
    font = instancer.instantiateVariableFont(font, {"FILL": fill, "GRAD": 0, "opsz": 24, "wght": 400})
    removeOverlaps(font, ignoreErrors=True)
    em = font["head"].unitsPerEm
    font["hhea"].ascent = font["OS/2"].sTypoAscender = font["OS/2"].usWinAscent = em
    font["hhea"].descent = font["OS/2"].sTypoDescender = font["OS/2"].usWinDescent = 0
    family = f"Material Symbols Rounded {word}"
    names = font["name"]
    values = {
        1: family,
        3: family,
        4: family,
        6: f"MaterialSymbolsRounded-{word}",
        10: f"Material Symbols Rounded, changed: one instance (FILL {fill}, wght 400, GRAD 0, "
        "opsz 24), contours united, ligatures left out, lines of one em",
    }
    # the names of the axes and typographic families mean nothing in one instance
    names.names = [record for record in names.names if record.nameID in (0, 2, 5, 13, 14)]
    for name_id, value in values.items():
        names.setName(value, name_id, 3, 1, 0x409)
    for tag in ("STAT", "GSUB", "GPOS", "GDEF"):
        if tag in font:
            del font[tag]
    out = io.BytesIO()
    font.save(out)
    return out.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--check", action="store_true")
    parser.add_argument("font", type=pathlib.Path)
    arguments = parser.parse_args()
    data = arguments.font.read_bytes()
    if hashlib.sha256(data).hexdigest() != gen_icons.pin("MATERIAL3_PIN_SYMBOLS_SOURCE_SHA256"):
        print("make_symbol_fonts.py: not the variable font of the pin", file=sys.stderr)
        return 2
    failed = False
    for name, (word, fill) in FILES.items():
        made = make(data, word, fill)
        path = gen_icons.ICONS_DIR / name
        if arguments.check:
            same = path.is_file() and path.read_bytes() == made
            failed |= not same
            print(f"{name}: {'is' if same else 'is NOT'} what a run writes")
        else:
            path.write_bytes(made)
            print(f"{name}: {len(made)} bytes, SHA-256 {hashlib.sha256(made).hexdigest()}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
