#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Writes the data of the animated icons from the source's generated files.

    gen_animated_icons.py <material_ui>            rewrite
                                                   src/material3/animatedicon/animatedicondata.cpp
    gen_animated_icons.py --check <material_ui>    fail if that file is not what a run writes

<material_ui> is the directory of an unpacked material_ui at the version in
cmake/SourcePin.cmake, the one that holds its pubspec.yaml. See README.md.

The source's files (lib/src/animated_icons/data/<icon>.g.dart) are written by a tool of its
own. This script understands exactly the form that tool gives them and stops at anything
else: a number that is not read is an error, never a gap. The numbers are copied as they are
written there, digit by digit, so the C++ compiler reads the doubles that Dart reads.
"""

import argparse
import difflib
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "icons"))
sys.dont_write_bytecode = True

from gen_icons import Failure, checked_source_dir  # noqa: E402

OUTPUT = REPO / "src" / "material3" / "animatedicon" / "animatedicondata.cpp"
SOURCE_DATA = "lib/src/animated_icons/data"

# The icons that are ported: the name of the source's constant in AnimatedIcons. The order is
# that of the enumeration in animatedicons.h.
ICONS = ("play_pause",)

NUMBER = r"-?\d+(?:\.\d+)?(?:e-?\d+)?"
TOKEN = re.compile(
    r"\s+|(?P<comment>//[^\n]*)|(?P<number>" + NUMBER + r")|(?P<word>[A-Za-z_$][\w$]*)"
    r"|(?P<punctuation>[()\[\]<>{},:;='./*])"
)


class Reader:
    """The tokens of a file, each with its line."""

    def __init__(self, path):
        self.name = path.name
        text = path.read_text(encoding="utf-8")
        self.tokens = []
        position = 0
        line = 1
        while position < len(text):
            match = TOKEN.match(text, position)
            if not match:
                raise Failure(f"{self.name}:{line}: not understood: {text[position:position + 20]!r}")
            if match.lastgroup and match.lastgroup != "comment":
                self.tokens.append((match.group(), match.lastgroup, line))
            line += match.group().count("\n")
            position = match.end()
        self.index = 0

    def line(self):
        return self.tokens[self.index][2] if self.index < len(self.tokens) else "end"

    def peek(self, text):
        return self.index < len(self.tokens) and self.tokens[self.index][0] == text

    def expect(self, *texts):
        for text in texts:
            if not self.peek(text):
                found = self.tokens[self.index][0] if self.index < len(self.tokens) else "the end"
                raise Failure(f"{self.name}:{self.line()}: expected {text!r}, found {found!r}")
            self.index += 1

    def number(self):
        if self.index >= len(self.tokens) or self.tokens[self.index][1] != "number":
            raise Failure(f"{self.name}:{self.line()}: expected a number")
        self.index += 1
        return self.tokens[self.index - 1][0]

    def items(self, end, item):
        """item, item, ... with or without a comma at the end, and the end."""
        found = []
        while not self.peek(end):
            found.append(item())
            if not self.peek(end):
                self.expect(",")
        self.expect(end)
        return found


def read_offset(reader):
    reader.expect("Offset", "(")
    x = reader.number()
    reader.expect(",")
    y = reader.number()
    reader.expect(")")
    return x, y


def read_points(reader):
    """<Offset>[...]: (line, points)"""
    line = reader.line()
    reader.expect("<", "Offset", ">", "[")
    points = reader.items("]", lambda: read_offset(reader))
    if not points:
        raise Failure(f"{reader.name}:{line}: no points")
    return line, points


def read_command(reader):
    """(kind, [(line, points), ...])"""
    for kind, count in (("_PathMoveTo", 1), ("_PathCubicTo", 3), ("_PathClose", 0)):
        if reader.peek(kind):
            reader.expect(kind, "(")
            lists = reader.items(")", lambda: read_points(reader))
            if len(lists) != count:
                raise Failure(f"{reader.name}:{reader.line()}: {kind} with {len(lists)} lists")
            return kind, lists
    # _PathLineTo is in the source's code but in none of its icons (animated_icons.dart:264-275)
    raise Failure(f"{reader.name}:{reader.line()}: a command that is not ported")


def read_contours(reader, commands):
    """The contours of a path: [(start, [control 1, control 2, target, ...])]"""
    contours = []
    closed = True
    for kind, lists in commands:
        if (kind == "_PathMoveTo") != closed:
            raise Failure(f"{reader.name}: a contour that is not a move, curves and a close")
        if kind == "_PathMoveTo":
            contours.append((lists[0], []))
        elif kind == "_PathCubicTo":
            contours[-1][1].extend(lists)
        closed = kind == "_PathClose"
    if not closed or not contours or any(not curves for _, curves in contours):
        raise Failure(f"{reader.name}: a contour that is not a move, curves and a close")
    return contours


def read_path(reader):
    line = reader.line()
    reader.expect("_PathFrames", "(", "opacities", ":", "<", "double", ">", "[")
    opacities = reader.items("]", reader.number)
    reader.expect(",", "commands", ":", "<", "_PathCommand", ">", "[")
    commands = reader.items("]", lambda: read_command(reader))
    if reader.peek(","):
        reader.expect(",")
    reader.expect(")")
    if not opacities:
        raise Failure(f"{reader.name}:{line}: no opacities")
    return line, opacities, read_contours(reader, commands)


def read_icon(source_dir, icon):
    reader = Reader(source_dir / SOURCE_DATA / f"{icon}.g.dart")
    reader.expect("part", "of", "'", ".", ".", "/", ".", ".", "/", "animated_icons", ".", "dart",
                  "'", ";")
    line = reader.line()
    reader.expect("const", "_AnimatedIconData", f"_${icon}", "=", "_AnimatedIconData", "(", "Size",
                  "(")
    width = reader.number()
    reader.expect(",")
    height = reader.number()
    reader.expect(")", ",", "<", "_PathFrames", ">", "[")
    paths = reader.items("]", lambda: read_path(reader))
    mirrored = False
    if reader.peek(","):
        reader.expect(",")
        if reader.peek("matchTextDirection"):
            reader.expect("matchTextDirection", ":", "true")
            mirrored = True
            if reader.peek(","):
                reader.expect(",")
    reader.expect(")", ";")
    if reader.index != len(reader.tokens):
        raise Failure(f"{reader.name}:{reader.line()}: more than the icon")
    return line, width, height, paths, mirrored


HEADER = """\
// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui {version},
// https://github.com/flutter/packages): the data of its animated icons
// ({files}).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).
//
// Written by tools/animated_icons/gen_animated_icons.py. Do not edit it: change the script and
// run it again. The CTest entry animatedicon/data compares this file with what it writes.

#include "animatedicondata_p.h"

namespace Material3 {{

namespace {{
"""


def write_points(name, line, points):
    lines = [f"constexpr QPointF {name}[] = {{ // :{line}"]
    lines += [f"    {{ {x}, {y} }}," for x, y in points]
    lines.append("};")
    return lines


def generate(source_dir):
    version = checked_source_dir(source_dir)
    files = ", ".join(f"animated_icons/data/{icon}.g.dart" for icon in ICONS)
    out = HEADER.format(version=version, files=files).splitlines()
    functions = []
    for icon in ICONS:
        line, width, height, paths, mirrored = read_icon(source_dir, icon)
        camel = "".join(word.capitalize() for word in icon.split("_"))
        camel = camel[0].lower() + camel[1:]
        out += ["", f"// {icon}.g.dart, which the lines below mean"]
        path_rows = []
        for p, (path_line, opacities, contours) in enumerate(paths):
            name = f"{camel}{p}"
            out += ["", f"constexpr double {name}Opacities[] = {{ // :{path_line + 1}"]
            out += [f"    {opacity}," for opacity in opacities]
            out.append("};")
            contour_rows = []
            for c, ((start_line, start), curves) in enumerate(contours):
                contour = f"{name}Contour{c}"
                out += write_points(f"{contour}Start", start_line, start)
                rows = []
                for i in range(0, len(curves), 3):
                    names = []
                    for part, (points_line, points) in zip(("Control0", "Control1", "Target"),
                                                           curves[i:i + 3]):
                        names.append(f"{contour}Curve{i // 3}{part}")
                        out += write_points(names[-1], points_line, points)
                    rows.append("    { " + ",\n      ".join(names) + " },")
                out += [f"constexpr AnimatedIconCurve {contour}Curves[] = {{", *rows, "};"]
                contour_rows.append(f"    {{ {contour}Start, {contour}Curves }},")
            out += [f"constexpr AnimatedIconContour {name}Contours[] = {{", *contour_rows, "};"]
            path_rows.append(f"    {{ {name}Opacities, {name}Contours }}, // :{path_line}")
        out += ["", f"constexpr AnimatedIconPath {camel}Paths[] = {{", *path_rows, "};",
                f"constexpr AnimatedIconData {camel} = {{ // :{line}",
                f"    {{ {width}, {height} }}, {camel}Paths, {'true' if mirrored else 'false'}",
                "};"]
        functions.append(camel)
    out += ["", "} // namespace", "",
            "QSpan<const AnimatedIconData> animatedIconData()", "{",
            "    // in the order of AnimatedIcons::Icon",
            "    static constexpr AnimatedIconData icons[] = { " + ", ".join(functions) + " };",
            "    return icons;", "}", "", "} // namespace Material3"]
    return "\n".join(out) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--check", action="store_true", help="compare instead of writing")
    parser.add_argument("material_ui", type=pathlib.Path)
    arguments = parser.parse_args()
    try:
        text = generate(arguments.material_ui)
    except (Failure, OSError) as failure:
        print(f"error: {failure}", file=sys.stderr)
        return 1
    if not arguments.check:
        OUTPUT.write_text(text, encoding="utf-8")
        print(f"wrote {OUTPUT.relative_to(REPO)}")
        return 0
    present = OUTPUT.read_text(encoding="utf-8")
    if present == text:
        print(f"{OUTPUT.relative_to(REPO)} is what the source gives")
        return 0
    sys.stdout.writelines(list(difflib.unified_diff(
        present.splitlines(keepends=True), text.splitlines(keepends=True),
        OUTPUT.name, "from the source"))[:40])
    print(f"error: {OUTPUT.relative_to(REPO)} is not what the source gives", file=sys.stderr)
    return 1


if __name__ == "__main__":
    sys.exit(main())
