#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Checks the table of icon names against the reviewed lists and the pinned numbers.

    check_lists.py

Needs nothing from outside the repository: it reads src/material3/icons/icontable.cpp,
the .codepoints lists beside it and the lists beside this script. It fails when the
table does not follow from the lists, when the lists overlap or contradict their own
rules, or when a number is not the one written down here. The numbers are those of
docs/decisions/0014: a new pin of the source or of the fonts shows up here as a changed
number, to be reviewed, and is not swallowed. See README.md.
"""

import collections
import re
import sys

import gen_icons
from gen_icons import CLEAR_MIN_PIXELS, NEAR_MAX_PIXELS, STYLES, Failure

# The numbers of the table at the pins of cmake/SourcePin.cmake.
NAMES = 8825
# aliases.txt, by section
ALIASES = {gen_icons.ALIAS_NO_UPSTREAM_NAME: 23, gen_icons.ALIAS_OTHER_DRAWING: 2}
# reassigned.txt: by the style of the font that draws the name, and of those the names
# that are pixel-equal there
REASSIGNED = {"outlined": 125, "rounded": 19, "sharp": 33}
REASSIGNED_EQUAL = {"outlined": 124, "rounded": 17, "sharp": 32}
# near.txt
NEAR = 73
# differing.txt, by class
DIFFERING = {"slight": 25, "clear": 14}
# the names drawn by each font file
DRAWN_BY = {"regular": 2055, "outlined": 2319, "rounded": 2218, "sharp": 2233}
# Names whose glyph is pixel-equal to the original's drawing: all that are in none of
# reassigned.txt (as near), near.txt and differing.txt.
EQUAL = 8709

ENTRY = re.compile(
    r"^    \{0x(?P<code>[0-9a-f]+), [01], \d, \d+, \d+, (?P<font>\d)\},"
    r" // (?P<name>[a-z0-9_]+), icons\.dart:\d+; (?P<style>[a-z]+) (?P<upstream>[a-z0-9_]+)$",
    re.MULTILINE,
)


def read_table():
    """The entries of icontable.cpp as {name: (style, upstream name, code point)}."""
    text = gen_icons.OUTPUT.read_text(encoding="utf-8")
    count = re.search(r"^constexpr int entryCount = (\d+);$", text, re.MULTILINE)
    table = {}
    for match in ENTRY.finditer(text):
        style = match.group("style")
        if style not in STYLES or STYLES.index(style) != int(match.group("font")):
            raise Failure(f"{match.group('name')}: font {match.group('font')} is not {style}")
        table[match.group("name")] = (style, match.group("upstream"), int(match.group("code"), 16))
    if not count or int(count.group(1)) != len(table):
        raise Failure(f"{gen_icons.OUTPUT.name}: entryCount is not the number of entries read")
    for style in STYLES:
        if f'    "{gen_icons.FONT_FILES[style]}", // {style}\n' not in text:
            raise Failure(f"{gen_icons.OUTPUT.name}: no font file of the style {style}")
    return table


def check():
    problems = []

    def expect(what, actual, expected):
        if actual != expected:
            problems.append(f"{what}: {actual}, expected {expected}")

    table = read_table()
    codepoints = gen_icons.read_codepoints()
    aliases = gen_icons.read_aliases()
    reassigned = gen_icons.read_reassigned()
    near = gen_icons.read_near()
    differing = gen_icons.read_differing()

    expect("names in the table", len(table), NAMES)
    if list(table) != sorted(table):
        problems.append("the table is not sorted by name")

    # every name has a font file and a code point of that file's list, and both are what
    # the rules and the lists give
    glyphs = gen_icons.resolve(list(table), codepoints, aliases, reassigned)
    for name, (style, upstream, code) in table.items():
        if codepoints[style].get(upstream) != code:
            problems.append(f"{name}: {code:#x} is not {upstream} in the {style} list")
        if glyphs[name][:2] != (style, upstream):
            problems.append(f"{name}: the table has {style} {upstream}, the lists give {glyphs[name]}")

    # the lists are disjoint: an alias is pixel-equal and nothing else, and a name is
    # reassigned, near or differing, not two of them
    lists = {
        "aliases.txt": aliases,
        "reassigned.txt": reassigned,
        "near.txt": near,
        "differing.txt": differing,
    }
    seen = {}
    for file_name, listed in lists.items():
        for name in listed:
            if name not in table:
                problems.append(f"{file_name}: {name} is not a name of the table")
            if name in seen:
                problems.append(f"{name} is in {seen[name]} and in {file_name}")
            seen[name] = file_name

    # each list keeps to its own rule
    for name, (section, style, upstream, own) in aliases.items():
        if section == gen_icons.ALIAS_OTHER_DRAWING and own <= NEAR_MAX_PIXELS:
            problems.append(f"aliases.txt: {name}: {own} pixels is no other drawing")
    for name, (style, pixels, own) in reassigned.items():
        if not (pixels < own and pixels <= NEAR_MAX_PIXELS):
            problems.append(f"reassigned.txt: {name}: {pixels} pixels is not closer and near")
        if name in table and style == gen_icons.own_glyph(name, codepoints, aliases)[0]:
            problems.append(f"reassigned.txt: {name}: {style} is its own style")
    for name, pixels in near.items():
        if not 1 <= pixels <= NEAR_MAX_PIXELS:
            problems.append(f"near.txt: {name}: {pixels} pixels is not near")
    for name, (section, pixels) in differing.items():
        if pixels <= NEAR_MAX_PIXELS or (pixels < CLEAR_MIN_PIXELS) != (section == "slight"):
            problems.append(f"differing.txt: {name}: {pixels} pixels is not {section}")

    # the pinned numbers
    expect(
        "aliases.txt by section",
        dict(collections.Counter(alias[0] for alias in aliases.values())),
        ALIASES,
    )
    expect(
        "reassigned.txt by style",
        dict(collections.Counter(entry[0] for entry in reassigned.values())),
        REASSIGNED,
    )
    expect(
        "reassigned.txt, pixel-equal, by style",
        dict(collections.Counter(entry[0] for entry in reassigned.values() if entry[1] == 0)),
        REASSIGNED_EQUAL,
    )
    expect("near.txt", len(near), NEAR)
    expect(
        "differing.txt by class",
        dict(collections.Counter(entry[0] for entry in differing.values())),
        DIFFERING,
    )
    expect(
        "names by font file",
        dict(collections.Counter(entry[0] for entry in table.values())),
        DRAWN_BY,
    )
    not_equal = sum(1 for entry in reassigned.values() if entry[1] != 0) + len(near) + len(differing)
    expect("pixel-equal names", len(table) - not_equal, EQUAL)
    return problems, len(table)


def main():
    try:
        problems, names = check()
    except (Failure, OSError) as failure:
        print(f"check_lists.py: {failure}", file=sys.stderr)
        return 2
    if problems:
        for problem in problems:
            print(problem, file=sys.stderr)
        print(f"check_lists.py: {len(problems)} problems", file=sys.stderr)
        return 1
    print(
        f"check_lists.py: the table of {names} names follows from the lists, and the numbers "
        "are the pinned ones"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
