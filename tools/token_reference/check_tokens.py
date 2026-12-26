#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Compares the token singletons of the module with the source they are ported from.

    check_tokens.py --dump <Material3TokenDump> --source <material_ui directory>

<material_ui directory> is an unpacked material_ui at the version pinned in
cmake/SourcePin.cmake (the directory that holds its pubspec.yaml). --dump names the
program built from dump_tokens.cpp, which prints the six singletons and the geometry of the
text theme as JSON.

  Durations, Easings   every constant of the source's classes Durations and Easing
                       (lib/src/generated/motion_defaults_m3.g.dart) is compared by name
                       and value, in both directions.
  Springs              the same with every constant of the source's class Springs
                       (lib/src/generated/motion_defaults_m3e.g.dart): mass, stiffness and
                       damping, which is the damping coefficient there and here.
  Shapes, Elevations,  the source has no class for them. Every value has one line of the
  StateLayers          source in CITATIONS below; the number on that line is compared, and
                       a value without a citation is an error. In the other direction,
                       every corner radius that the Material 3 Expressive defaults write
                       out (lib/src/generated/*_m3e.g.dart) has to be a value of Shapes: a
                       corner size that a new version brings is reported.
  TextTheme            the geometry of every style (fontSize, fontWeight, letterSpacing,
                       height): every style of the source's _M3ETypography.englishLike
                       (lib/src/generated/typography_defaults_m3e.g.dart), the fifteen and
                       their emphasized variants, is compared by name and value, in both
                       directions, and the fifteen of _M3Typography.englishLike
                       (lib/src/generated/typography_defaults_m3.g.dart) as well, which
                       have to be the same numbers.

Exit code 0: all equal. 1: differences, printed one per line. 77: no source directory was
given, nothing was checked (CTest reports the test as skipped). 2: wrong usage.
"""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

SKIPPED = 77

MOTION_FILE = "lib/src/generated/motion_defaults_m3.g.dart"

SPRINGS_FILE = "lib/src/generated/motion_defaults_m3e.g.dart"

TYPOGRAPHY_FILE = "lib/src/generated/typography_defaults_m3.g.dart"
TYPOGRAPHY_CLASS = "_M3Typography"

EXPRESSIVE_TYPOGRAPHY_FILE = "lib/src/generated/typography_defaults_m3e.g.dart"
EXPRESSIVE_TYPOGRAPHY_CLASS = "_M3ETypography"

# a style of a generated text theme, which the source writes over several lines
TEXT_STYLE = re.compile(r"(\w+): TextStyle\((.*?)\n    \),", re.DOTALL)
TEXT_STYLE_FIELDS = {
    "fontSize": re.compile(r"fontSize: (-?[\d.]+),"),
    "fontWeight": re.compile(r"fontWeight: FontWeight\.w(\d+),"),
    "letterSpacing": re.compile(r"letterSpacing: (-?[\d.]+),"),
    "lineHeight": re.compile(r"height: (-?[\d.]+),"),
}

DURATION = re.compile(r"static const Duration (\w+) = Duration\(milliseconds: (\d+)\);")
CUBIC = re.compile(r"static const Curve (\w+) = Cubic\(([^)]*)\);")
CLASS = re.compile(r"^abstract final class (\w+) \{")
# a constant of the source's Springs, which the source writes over several lines
SPRING = re.compile(r"static const SpringDescription (\w+) = SpringDescription\(\s*"
                    r"mass: ([\d.]+),\s*stiffness: ([\d.]+),\s*damping: ([\d.]+),?\s*\);")

NUMBER = r"(\d+(?:\.\d+)?)"

# the defaults of Material 3 Expressive, below lib/src/generated/
EXPRESSIVE_DEFAULTS = "*_m3e.g.dart"
RADIUS = re.compile(r"Radius\.circular\(([^)]*)\)")

# (singleton, name): (file below lib/src/, line, pattern). The first group of the pattern is
# the value; a pattern without a group only has to be found on the line.
CITATIONS = {
    ("Shapes", "none"): ("generated/list_tile_defaults_m3.g.dart", 16,
                         r"const RoundedRectangleBorder\(\)"),
    ("Shapes", "extraSmall"): ("generated/menu_defaults_m3.g.dart", 19,
                               r"BorderRadius\.all\(Radius\.circular\(" + NUMBER),
    ("Shapes", "small"): ("generated/chip_defaults_m3.g.dart", 14,
                          r"BorderRadius\.all\(Radius\.circular\(" + NUMBER),
    ("Shapes", "medium"): ("generated/card_defaults_m3.g.dart", 28,
                           r"BorderRadius\.all\(Radius\.circular\(" + NUMBER),
    ("Shapes", "large"): ("generated/fab_defaults_m3.g.dart", 47,
                          r"BorderRadius\.all\(Radius\.circular\(" + NUMBER),
    ("Shapes", "extraLarge"): ("generated/dialog_defaults_m3.g.dart", 15,
                               r"BorderRadius\.all\(Radius\.circular\(" + NUMBER),
    ("Shapes", "full"): ("generated/filled_button_defaults_m3.g.dart", 122,
                         r"StadiumBorder\(\)"),
    ("Shapes", "extraSmallTop"): ("input_border.dart", 156,
                                  r"topLeft: Radius\.circular\(" + NUMBER),
    ("Shapes", "extraLargeTop"): ("generated/bottom_sheet_defaults_m3.g.dart", 16,
                                  r"BorderRadius\.vertical\(top: Radius\.circular\(" + NUMBER),
    ("Shapes", "largeStart"): ("generated/drawer_defaults_m3.g.dart", 40,
                               r"horizontal\(start: Radius\.circular\(" + NUMBER),
    ("Shapes", "largeEnd"): ("generated/drawer_defaults_m3.g.dart", 32,
                             r"horizontal\(end: Radius\.circular\(" + NUMBER),
    ("Elevations", "level0"): ("elevation_overlay.dart", 164,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 0"),
    ("Elevations", "level1"): ("elevation_overlay.dart", 165,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 1"),
    ("Elevations", "level2"): ("elevation_overlay.dart", 166,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 2"),
    ("Elevations", "level3"): ("elevation_overlay.dart", 167,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 3"),
    ("Elevations", "level4"): ("elevation_overlay.dart", 168,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 4"),
    ("Elevations", "level5"): ("elevation_overlay.dart", 169,
                               r"_ElevationOpacity\(" + NUMBER + r", .*// Elevation level 5"),
    ("StateLayers", "hoverOpacity"): ("generated/filled_button_defaults_m3.g.dart", 50,
                                      r"withOpacity\(" + NUMBER),
    ("StateLayers", "focusOpacity"): ("generated/filled_button_defaults_m3.g.dart", 53,
                                      r"withOpacity\(" + NUMBER),
    ("StateLayers", "pressedOpacity"): ("generated/filled_button_defaults_m3.g.dart", 47,
                                        r"withOpacity\(" + NUMBER),
    ("StateLayers", "disabledContentOpacity"): ("generated/filled_button_defaults_m3.g.dart", 38,
                                                r"withOpacity\(" + NUMBER),
    ("StateLayers", "disabledContainerOpacity"): ("generated/filled_button_defaults_m3.g.dart",
                                                  29, r"withOpacity\(" + NUMBER),
}

# Values that are a number here although the source's line has none: what the number is
# compared with instead.
WITHOUT_NUMBER = {
    # a RoundedRectangleBorder without arguments has no rounded corner
    ("Shapes", "none"): lambda value: value == 0,
    # StadiumBorder has no radius: any radius no item is ever half as long as
    ("Shapes", "full"): lambda value: value >= 10000,
}


def parse_motion(source_dir):
    """The constants of the source's Durations and Easing: ({name: ms}, {name: [a, b, c, d]})."""
    durations = {}
    curves = {}
    current = None
    for line in (source_dir / MOTION_FILE).read_text(encoding="utf-8").splitlines():
        match = CLASS.match(line)
        if match:
            current = match.group(1)
            continue
        match = DURATION.search(line)
        if match and current == "Durations":
            durations[match.group(1)] = int(match.group(2))
        match = CUBIC.search(line)
        if match and current == "Easing":
            curves[match.group(1)] = [float(number) for number in match.group(2).split(",")]
    return durations, curves


def parse_springs(source_dir):
    """The constants of the source's Springs: {name: {mass, stiffness, damping}}."""
    text = (source_dir / SPRINGS_FILE).read_text(encoding="utf-8")
    start = re.search(r"^abstract final class Springs \{", text, re.MULTILINE)
    if not start:
        return {}
    # to the end of the class, the first closing brace at the start of a line
    end = text.find("\n}", start.end())
    return {match.group(1): {"mass": float(match.group(2)), "stiffness": float(match.group(3)),
                             "damping": float(match.group(4))}
            for match in SPRING.finditer(text, start.end(), end if end >= 0 else len(text))}


def parse_text_theme(source_dir, file, source_class):
    """The styles of englishLike of a generated typography class: {name: {field: number}}."""
    text = (source_dir / file).read_text(encoding="utf-8")
    class_start = re.search(rf"^abstract final class {source_class} \{{", text, re.MULTILINE)
    if not class_start:
        return {}
    start = text.find("static const TextTheme englishLike = TextTheme(", class_start.end())
    if start < 0:
        return {}
    # to the end of the text theme, the first line that closes it
    end = text.find("\n  );", start)
    styles = {}
    for match in TEXT_STYLE.finditer(text, start, end if end >= 0 else len(text)):
        fields = {}
        for field, pattern in TEXT_STYLE_FIELDS.items():
            number = pattern.search(match.group(2))
            fields[field] = float(number.group(1)) if number else None
        styles[match.group(1)] = fields
    return styles


def pinned_version():
    pin = Path(__file__).resolve().parents[2] / "cmake" / "SourcePin.cmake"
    match = re.search(r'set\(MATERIAL3_PIN_MATERIAL_UI_VERSION "([^"]+)"\)',
                      pin.read_text(encoding="utf-8"))
    return match.group(1) if match else None


def source_version(source_dir):
    match = re.search(r"^version:\s*(\S+)", (source_dir / "pubspec.yaml").read_text(encoding="utf-8"),
                      re.MULTILINE)
    return match.group(1) if match else None


def compare_class(singleton, source_class, ours, theirs, differences):
    for name in sorted(theirs.keys() - ours.keys()):
        differences.append(f"{singleton}.{name}: missing here; {source_class}.{name} is "
                           f"{theirs[name]} in the source")
    for name in sorted(ours.keys() - theirs.keys()):
        differences.append(f"{singleton}.{name}: is {ours[name]} here, but the source's "
                           f"{source_class} has no {name}")
    for name in sorted(ours.keys() & theirs.keys()):
        if ours[name] != theirs[name]:
            differences.append(f"{singleton}.{name}: {ours[name]} here, {theirs[name]} in the "
                               f"source")


def compare_citations(dump, source_dir, differences):
    for singleton in ("Shapes", "Elevations", "StateLayers"):
        for name, value in dump.get(singleton, {}).items():
            if (singleton, name) not in CITATIONS:
                differences.append(f"{singleton}.{name}: is {value} here, without a line of "
                                   f"the source in CITATIONS")
    for (singleton, name), (file, line_number, pattern) in CITATIONS.items():
        where = f"{file}:{line_number}"
        if name not in dump.get(singleton, {}):
            differences.append(f"{singleton}.{name}: missing here; cited from {where}")
            continue
        value = dump[singleton][name]
        lines = (source_dir / "lib" / "src" / file).read_text(encoding="utf-8").splitlines()
        line = lines[line_number - 1] if line_number <= len(lines) else ""
        match = re.search(pattern, line)
        if not match:
            differences.append(f"{singleton}.{name}: {where} does not hold what is cited: "
                               f"'{line.strip()}'")
        elif match.groups():
            if float(match.group(1)) != value:
                differences.append(f"{singleton}.{name}: {value} here, {match.group(1)} in "
                                   f"the source ({where})")
        elif not WITHOUT_NUMBER[(singleton, name)](value):
            differences.append(f"{singleton}.{name}: {value} here does not fit {where}: "
                               f"'{line.strip()}'")


def compare_expressive_radii(dump, source_dir, differences):
    """Every corner radius of the Expressive defaults is a value of Shapes.

    The source has no class of corner sizes and no token of that level that Shapes lacks:
    its Expressive defaults write out the radii of the Material 3 scale. A radius that is
    none of them, as a later version may bring one (the sizes that level calls increased,
    for example), is reported with its line and needs its value in Shapes.
    """
    ours = {value for value in dump.get("Shapes", {}).values()}
    count = 0
    for file in sorted((source_dir / "lib" / "src" / "generated").glob(EXPRESSIVE_DEFAULTS)):
        for number, line in enumerate(file.read_text(encoding="utf-8").splitlines(), 1):
            for match in RADIUS.finditer(line):
                count += 1
                where = f"generated/{file.name}:{number}"
                try:
                    radius = float(match.group(1))
                except ValueError:
                    differences.append(f"Shapes: {where} has a radius that is no number: "
                                       f"'{match.group(1)}'")
                    continue
                if radius not in ours:
                    differences.append(f"Shapes: no value {radius}, the corner radius of "
                                       f"{where}")
    return count


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--dump", required=True, help="the program Material3TokenDump")
    parser.add_argument("--source", default="",
                        help="an unpacked material_ui at the pinned version; empty: skip")
    arguments = parser.parse_args()

    if not arguments.source:
        print("No source directory (MATERIAL3_SOURCE_DIR is empty): nothing checked.")
        return SKIPPED
    source_dir = Path(arguments.source)
    for file in (MOTION_FILE, SPRINGS_FILE, TYPOGRAPHY_FILE, EXPRESSIVE_TYPOGRAPHY_FILE):
        if not (source_dir / file).is_file():
            print(f"error: {source_dir} is not an unpacked material_ui: no {file}",
                  file=sys.stderr)
            return 2
    if source_version(source_dir) != pinned_version():
        print(f"error: {source_dir} is material_ui {source_version(source_dir)}, the pinned "
              f"version is {pinned_version()} (cmake/SourcePin.cmake)", file=sys.stderr)
        return 2

    dump = json.loads(subprocess.run([arguments.dump], check=True, capture_output=True,
                                     text=True).stdout)
    durations, curves = parse_motion(source_dir)
    springs = parse_springs(source_dir)

    differences = []
    compare_class("Durations", "Durations", dump.get("Durations", {}), durations, differences)
    # a curve is exposed as the list a QML animation takes: the two control points and the
    # end point 1, 1
    compare_class("Easings", "Easing", dump.get("Easings", {}),
                  {name: cubic + [1.0, 1.0] for name, cubic in curves.items()}, differences)
    compare_class("Springs", "Springs", dump.get("Springs", {}), springs, differences)
    text_theme = dump.get("TextTheme", {})
    expressive_styles = parse_text_theme(source_dir, EXPRESSIVE_TYPOGRAPHY_FILE,
                                         EXPRESSIVE_TYPOGRAPHY_CLASS)
    compare_class("TextTheme", f"{EXPRESSIVE_TYPOGRAPHY_CLASS}.englishLike", text_theme,
                  expressive_styles, differences)
    # the fifteen of Material 3 are among them, with the same numbers
    styles = parse_text_theme(source_dir, TYPOGRAPHY_FILE, TYPOGRAPHY_CLASS)
    compare_class("TextTheme", f"{TYPOGRAPHY_CLASS}.englishLike",
                  {name: text_theme[name] for name in styles if name in text_theme}, styles,
                  differences)
    compare_citations(dump, source_dir, differences)
    radii = compare_expressive_radii(dump, source_dir, differences)

    if differences:
        print(f"{len(differences)} difference(s) between the token singletons and the source:")
        for difference in differences:
            print("  " + difference)
        return 1
    print(f"Equal: {len(durations)} durations, {len(curves)} curves, {len(springs)} springs, "
          f"{len(expressive_styles)} text styles ({len(styles)} of them also of Material 3), "
          f"{len(CITATIONS)} cited values, {radii} corner radii of the Expressive defaults.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
