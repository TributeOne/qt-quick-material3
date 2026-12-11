#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Measures every icon against the original's icon font and checks the reviewed lists.

    check_drawings.py <material_ui> [--font <file>]            check the lists
    check_drawings.py <material_ui> [--font <file>] --write    rewrite the measured lists

<material_ui> is the directory of an unpacked material_ui at the version in
cmake/SourcePin.cmake. The font is MaterialIcons-Regular.otf of the Flutter SDK at the
version pinned there, the font the original draws its icons with; it is not in this
repository. Without --font it is the file the environment variable
MATERIAL3_SOURCE_ICON_FONT names. Needs the Python package Pillow. Without the font or
without Pillow the script prints a line that starts with "Skipped:" and exits with 77.
See README.md.

The measure: the glyph of the original's font and the upstream glyph are each drawn
white on black at 96 pixels into an image of 128 by 128, at the same place. Counted are
the pixels whose gray values are at least 64 of 255 apart. 0 pixels is equal, 1 to 12
near (the same outline as TrueType and as CFF curves), more than 12 differs.

What follows from the measure, per name:
- A name whose own glyph (the one gen_icons.py finds without reassigned.txt) is not
  equal, while the glyph of the same upstream name in another style's font is closer and
  at most near, is drawn by that font: reassigned.txt. Among several such fonts the one
  with the fewest pixels, then the first of outlined, rounded, sharp, regular.
- A remaining name whose own glyph is near: near.txt.
- A remaining name whose own glyph differs: differing.txt, slight below 100 pixels and
  clear from there. None of them may have an equal glyph anywhere upstream: that would be
  a line for aliases.txt.
- A name of aliases.txt is equal to the glyph its line names.
"""

import argparse
import os
import pathlib
import sys

import gen_icons
from gen_icons import CLEAR_MIN_PIXELS, FONT_FILES, NEAR_MAX_PIXELS, STYLES, Failure

FONT_VARIABLE = "MATERIAL3_SOURCE_ICON_FONT"
SKIP_EXIT_CODE = 77

GLYPH_SIZE = 96
MARGIN = 16
MIN_DISTANCE = 64
# the order in which another style's font is preferred at the same number of pixels
REASSIGN_ORDER = ("outlined", "rounded", "sharp", "regular")

REASSIGNED_HEADER = """\
# Names of icons.dart that are drawn by the font file of another style than their own.
#
# The original's icon font does not always hold, under a name, the drawing the upstream
# font of the name's style holds: often it is the drawing of another style. A name is
# listed here when its own glyph is not pixel-equal to the original's and the glyph of
# the same upstream name in another style's font is closer and within 12 pixels. The name
# then is drawn by that font (docs/decisions/0014). Written by check_drawings.py --write
# and reviewed; check_drawings.py fails when a measurement gives another list.
#
# Fields: name in icons.dart, style of the font file that draws it, pixels there, pixels
# of the glyph in the name's own style.
"""
REASSIGNED_EQUAL = "# The other style's glyph is pixel-equal to the original's.\n[equal]\n"
REASSIGNED_NEAR = (
    "# The other style's glyph is near the original's (1 to 12 pixels) and closer than the\n"
    "# own style's.\n[near]\n"
)
NEAR_HEADER = """\
# Names of icons.dart whose glyph is near the original's drawing, not pixel-equal.
#
# The upstream glyph is the same drawing with another outline: 1 to 12 pixels by
# check_drawings.py, as between the TrueType and the CFF form of a curve. No other style's
# font has a closer glyph of the name (those names are in reassigned.txt). Written by
# check_drawings.py --write and reviewed; check_drawings.py fails when a measurement gives
# another list, so a new pin shows what changed.
#
# Fields: name in icons.dart, pixels.
[near]
"""
DIFFERING_HEADER = """\
# Names of icons.dart whose upstream glyph is another drawing than the original's.
#
# No upstream font holds the drawing of the original's icon font for these names: no
# glyph of the name is equal or near in any style, and no glyph of another name is equal.
# They are drawn with the upstream glyph of their own name and style, and so look
# different from the original (docs/decisions/0014). Written by check_drawings.py --write
# and reviewed; check_drawings.py fails when a measurement gives another list.
#
# Fields: name in icons.dart, pixels by check_drawings.py.
"""
DIFFERING_SLIGHT = (
    "# Slight: fewer than 100 pixels. The same icon, drawn a little differently.\n[slight]\n"
)
DIFFERING_CLEAR = "# Clear: 100 pixels or more. Visibly another drawing.\n[clear]\n"


def skip(reason):
    print(f"Skipped: {reason}")
    return SKIP_EXIT_CODE


class Drawings:
    """The glyphs as images, and the measure between two of them."""

    def __init__(self, image_modules, source_font, codepoints):
        self.image, self.image_draw, self.image_chops, image_font = image_modules
        self.source_font = image_font.truetype(str(source_font), GLYPH_SIZE)
        self.fonts = {
            style: image_font.truetype(str(gen_icons.ICONS_DIR / FONT_FILES[style]), GLYPH_SIZE)
            for style in STYLES
        }
        self.codepoints = codepoints
        self.cache = {}

    def draw(self, font, code):
        side = GLYPH_SIZE + 2 * MARGIN
        image = self.image.new("L", (side, side), 0)
        self.image_draw.Draw(image).text((MARGIN, MARGIN), chr(code), font=font, fill=255)
        return image

    def source(self, code):
        return self.draw(self.source_font, code)

    def upstream(self, style, name):
        key = (style, self.codepoints[style][name])
        if key not in self.cache:
            self.cache[key] = self.draw(self.fonts[style], key[1])
        return self.cache[key]

    def pixels(self, first, second):
        histogram = self.image_chops.difference(first, second).histogram()
        return sum(histogram[MIN_DISTANCE:])


def measure(icons, codepoints, aliases, drawings):
    """The lists a measurement gives, and what is wrong beyond them.

    Returns (reassigned, near, differing, problems, equal): the first three as
    gen_icons.py reads them from the files, equal as the number of names whose own glyph
    is equal.
    """
    reassigned = {}
    near = {}
    differing = {}
    problems = []
    equal = 0
    for name, code, _, _ in icons:
        source = drawings.source(code)
        if source.getbbox() is None:
            problems.append(f"{name}: the original's font draws nothing at {code:#x}")
            continue
        style, upstream, how = gen_icons.own_glyph(name, codepoints, aliases)
        own = drawings.pixels(source, drawings.upstream(style, upstream))
        if how == "alias":
            section, _, _, listed = aliases[name]
            if own != 0:
                problems.append(f"aliases.txt: {name}: {style} {upstream} is {own} pixels off")
            if section == gen_icons.ALIAS_OTHER_DRAWING:
                ruled = gen_icons.rule_glyph(name, codepoints)
                by_name = drawings.pixels(source, drawings.upstream(*ruled))
                if by_name != listed:
                    problems.append(
                        f"aliases.txt: {name}: its own name is {by_name} pixels off, not {listed}"
                    )
                if by_name <= NEAR_MAX_PIXELS:
                    problems.append(f"aliases.txt: {name}: its own name is no other drawing")
            equal += own == 0
            continue
        if own == 0:
            equal += 1
            continue
        others = [
            (drawings.pixels(source, drawings.upstream(other, upstream)), order, other)
            for order, other in enumerate(REASSIGN_ORDER)
            if other != style and upstream in codepoints[other]
        ]
        best = min(others) if others else None
        if best and best[0] < own and best[0] <= NEAR_MAX_PIXELS:
            reassigned[name] = (best[2], best[0], own)
        elif own <= NEAR_MAX_PIXELS:
            near[name] = own
        else:
            differing[name] = ("slight" if own < CLEAR_MIN_PIXELS else "clear", own)

    # the drawing of a differing name must be nowhere upstream
    for name, code, _, _ in icons:
        if name not in differing:
            continue
        source = drawings.source(code)
        for style in STYLES:
            for upstream in codepoints[style]:
                if drawings.pixels(source, drawings.upstream(style, upstream)) == 0:
                    problems.append(
                        f"{name}: {style} {upstream} is pixel-equal: a line for aliases.txt"
                    )
    return reassigned, near, differing, problems, equal


def compare(file_name, listed, measured):
    problems = []
    for name in sorted(set(listed) | set(measured)):
        if name not in measured:
            problems.append(f"{file_name}: {name} is listed, the measurement does not give it")
        elif name not in listed:
            problems.append(f"{file_name}: {name} is missing: {measured[name]}")
        elif listed[name] != measured[name]:
            problems.append(
                f"{file_name}: {name} is listed as {listed[name]}, measured {measured[name]}"
            )
    return problems


def table(rows):
    """Rows of fields as text, the first field padded to one width."""
    if not rows:
        return ""
    rows = [[str(field) for field in row] for row in rows]
    widths = [max(len(row[column]) for row in rows) for column in range(len(rows[0]))]
    return "".join(
        "  ".join(field.ljust(width) for field, width in zip(row, widths)).rstrip() + "\n"
        for row in rows
    )


def write_lists(reassigned, near, differing):
    def rows(entries, wanted):
        return [(name, *fields) for name, fields in sorted(entries.items()) if wanted(fields)]

    texts = {
        "reassigned.txt": REASSIGNED_HEADER
        + "\n"
        + REASSIGNED_EQUAL
        + table(rows(reassigned, lambda fields: fields[1] == 0))
        + "\n"
        + REASSIGNED_NEAR
        + table(rows(reassigned, lambda fields: fields[1] != 0)),
        "near.txt": NEAR_HEADER + table([(name, pixels) for name, pixels in sorted(near.items())]),
        "differing.txt": DIFFERING_HEADER
        + "\n"
        + DIFFERING_SLIGHT
        + table([(n, f[1]) for n, f in sorted(differing.items()) if f[0] == "slight"])
        + "\n"
        + DIFFERING_CLEAR
        + table([(n, f[1]) for n, f in sorted(differing.items()) if f[0] == "clear"]),
    }
    for file_name, text in texts.items():
        (gen_icons.TOOL_DIR / file_name).write_text(text, encoding="utf-8", newline="\n")
        print(f"check_drawings.py: wrote tools/icons/{file_name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source_dir", type=pathlib.Path, help="an unpacked material_ui")
    parser.add_argument(
        "--font", type=pathlib.Path, help=f"the original's icon font (default: ${FONT_VARIABLE})"
    )
    parser.add_argument(
        "--write", action="store_true", help="rewrite reassigned.txt, near.txt, differing.txt"
    )
    arguments = parser.parse_args()

    font = arguments.font or os.environ.get(FONT_VARIABLE)
    if not font:
        return skip(f"{FONT_VARIABLE} is not set: the original's icon font is not in the repo")
    try:
        import PIL
        from PIL import Image, ImageChops, ImageDraw, ImageFont, features
    except ImportError:
        return skip("the Python package Pillow is not installed")
    if not features.check("freetype2"):
        return skip("Pillow was built without FreeType")

    try:
        font = pathlib.Path(font)
        if not font.is_file():
            raise Failure(f"{font} is not a file")
        pinned = gen_icons.pin("MATERIAL3_PIN_FLUTTER_ICON_FONT_SHA256")
        if gen_icons.sha256_of(font) != pinned:
            raise Failure(
                f"{font.name} is not the font pinned in {gen_icons.PIN_FILE.name} "
                "(MATERIAL3_PIN_FLUTTER_ICON_FONT_SHA256)"
            )
        gen_icons.checked_source_dir(arguments.source_dir)
        icons = gen_icons.read_icons(arguments.source_dir)
        codepoints = gen_icons.read_codepoints()
        pinned_files = gen_icons.pinned_icon_files()
        for style in STYLES:
            path = gen_icons.ICONS_DIR / FONT_FILES[style]
            if gen_icons.sha256_of(path) != pinned_files[path.name]:
                raise Failure(f"{path.name} is not the file pinned in {gen_icons.PIN_FILE.name}")
        aliases = gen_icons.read_aliases()
        drawings = Drawings((Image, ImageDraw, ImageChops, ImageFont), font, codepoints)
        reassigned, near, differing, problems, equal = measure(
            icons, codepoints, aliases, drawings
        )
        if arguments.write:
            write_lists(reassigned, near, differing)
        problems += compare("reassigned.txt", gen_icons.read_reassigned(), reassigned)
        problems += compare("near.txt", gen_icons.read_near(), near)
        problems += compare("differing.txt", gen_icons.read_differing(), differing)
    except (Failure, OSError) as failure:
        print(f"check_drawings.py: {failure}", file=sys.stderr)
        return 2

    slight = sum(1 for fields in differing.values() if fields[0] == "slight")
    summary = (
        f"{len(icons)} icons: {equal} equal in their own font ({len(aliases)} of them by "
        f"aliases.txt), {len(reassigned)} drawn by another style's font "
        f"({sum(1 for fields in reassigned.values() if fields[1] == 0)} of them equal there), "
        f"{len(near)} near, {len(differing)} differing ({slight} slight, "
        f"{len(differing) - slight} clear)"
    )
    print(
        f"check_drawings.py: Pillow {PIL.__version__}, FreeType {features.version('freetype2')}"
    )
    if problems:
        for problem in problems:
            print(problem, file=sys.stderr)
        print(
            f"check_drawings.py: {len(problems)} differences between the lists and the "
            f"measurement ({summary})",
            file=sys.stderr,
        )
        return 1
    print(f"check_drawings.py: the lists are what the measurement gives ({summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
