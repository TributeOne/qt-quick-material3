#!/usr/bin/env python3
# SPDX-License-Identifier: BSD-3-Clause
"""Writes the table of icon names from the source's icons.dart and the upstream icon fonts.

    gen_icons.py <material_ui>            rewrite src/material3/icons/icontable.cpp
    gen_icons.py --check <material_ui>    fail if that file is not what a run would write

<material_ui> is the directory of an unpacked material_ui at the version in
cmake/SourcePin.cmake, the one that holds its pubspec.yaml. See README.md.

The names and the matchTextDirection flags are those of icons.dart. The glyph of a name is
one of the four font files of google/material-design-icons, with the code point of that
file's .codepoints list; which one is decided by the rules of own_glyph() and by the
reviewed lists beside this script (aliases.txt, reassigned.txt). This module is also what
check_lists.py and check_drawings.py read the lists with.
"""

import argparse
import difflib
import hashlib
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
TOOL_DIR = pathlib.Path(__file__).resolve().parent
PIN_FILE = REPO / "cmake" / "SourcePin.cmake"
ICONS_DIR = REPO / "src" / "material3" / "icons"
OUTPUT = ICONS_DIR / "icontable.cpp"
SOURCE_FILE = "lib/src/icons.dart"
FONT_FAMILY = "MaterialIcons"

# The styles of the icons, each with its font file. The suffix of a name in icons.dart
# selects the style, no suffix the regular one. The index of a style here is the index of
# its font file in the table (IconTable::fontFiles).
STYLES = ("regular", "outlined", "rounded", "sharp")
FONT_FILES = {
    "regular": "MaterialIcons-Regular.ttf",
    "outlined": "MaterialIconsOutlined-Regular.otf",
    "rounded": "MaterialIconsRound-Regular.otf",
    "sharp": "MaterialIconsSharp-Regular.otf",
}

# An upstream name may start with a number, a Dart identifier may not: icons.dart spells
# the number (eight_k is 8k, twenty_four_mp is 24mp, threesixty is 360). The digits are
# followed by the rest of the name directly (8k, 60fps_select) or after an underscore
# (6_ft_apart, 18_up_rating), whichever the upstream list has.
NUMBER_WORDS = {
    "one": 1,
    "two": 2,
    "three": 3,
    "four": 4,
    "five": 5,
    "six": 6,
    "seven": 7,
    "eight": 8,
    "nine": 9,
    "ten": 10,
    "eleven": 11,
    "twelve": 12,
    "thirteen": 13,
    "fourteen": 14,
    "fifteen": 15,
    "sixteen": 16,
    "seventeen": 17,
    "eighteen": 18,
    "nineteen": 19,
    "twenty": 20,
    "thirty": 30,
    "sixty": 60,
    "threesixty": 360,
}
# the words that follow "twenty" as its units (twenty_one_mp is 21mp)
UNIT_WORDS = ("one", "two", "three", "four", "five", "six", "seven", "eight", "nine")

# A name that an upstream list has twice, with the code point that is taken: the regular
# list has flourescent at ec31, the code point of fluorescent, and at f00d, the code point
# of both names in the other three lists. The two glyphs are the same drawing. Any other
# name listed twice is a failure.
TWICE_UPSTREAM = {("regular", "flourescent"): 0xF00D}

# A string literal of MSVC holds at most 65,535 bytes (error C2026), so the names are split
# over several arrays. The index of the array and the offset inside it are fields of an
# entry, see icontable_p.h.
MAX_CHUNK_BYTES = 60000
MAX_CHUNKS = 1 << 3
MAX_NAME_LENGTH = (1 << 7) - 1
MAX_CODE_POINT = 0x10FFFF

DECLARATION = re.compile(r"static const IconData\b")
ICON = re.compile(
    r"static const IconData (?P<name>[a-z][a-z0-9_]*) = IconData\(\s*"
    r"0x(?P<code>[0-9a-f]+),\s*"
    r"fontFamily: '(?P<family>[^']*)',?\s*"
    r"(?P<mirrored>matchTextDirection: true,?\s*)?"
    r"\);"
)

# The pixel measure of check_drawings.py, which the lists are written in: a drawing is
# equal at 0 pixels, near at 1 to NEAR_MAX_PIXELS and differs above. A differing drawing
# is slight below CLEAR_MIN_PIXELS and clear from there.
NEAR_MAX_PIXELS = 12
CLEAR_MIN_PIXELS = 100


class Failure(Exception):
    pass


def pin(name):
    """The value of set(<name> "<value>") in cmake/SourcePin.cmake."""
    match = re.search(
        r"set\(" + re.escape(name) + r'\s+"([^"]+)"\)', PIN_FILE.read_text(encoding="utf-8")
    )
    if not match:
        raise Failure(f"no {name} in {PIN_FILE}")
    return match.group(1)


def pinned_icon_files():
    """The files of the icon fonts with their SHA-256, as cmake/SourcePin.cmake has them."""
    text = PIN_FILE.read_text(encoding="utf-8")
    block = re.search(r"set\(MATERIAL3_PIN_ICONS_SHA256\b(.*?)\)", text, re.DOTALL)
    if not block:
        raise Failure(f"no MATERIAL3_PIN_ICONS_SHA256 in {PIN_FILE}")
    return dict(re.findall(r'"([^"=\s]+)=([0-9a-f]{64})"', block.group(1)))


def sha256_of(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_version(source_dir):
    pubspec = source_dir / "pubspec.yaml"
    if not pubspec.is_file():
        raise Failure(f"{pubspec} not found: pass the directory of an unpacked material_ui")
    text = pubspec.read_text(encoding="utf-8")
    name = re.search(r"^name:\s*(\S+)", text, re.MULTILINE)
    version = re.search(r"^version:\s*(\S+)", text, re.MULTILINE)
    if not name or name.group(1) != "material_ui" or not version:
        raise Failure(f"{pubspec} is not the pubspec of material_ui")
    return version.group(1)


def checked_source_dir(source_dir):
    """source_dir if it is material_ui at the pinned version; its version."""
    version = source_version(source_dir)
    pinned = pin("MATERIAL3_PIN_MATERIAL_UI_VERSION")
    if version != pinned:
        raise Failure(f"{source_dir} is material_ui {version}, {PIN_FILE.name} pins {pinned}")
    return version


def read_icons(source_dir):
    """The icons of icons.dart as (name, code point, mirrored, line), sorted by name.

    The code point is the one of the font the source draws with. The table does not use
    it; check_drawings.py draws the source's glyph with it.
    """
    text = (source_dir / SOURCE_FILE).read_text(encoding="utf-8")
    icons = []
    line = 1
    position = 0
    for match in ICON.finditer(text):
        if match.group("family") != FONT_FAMILY:
            raise Failure(f"{match.group('name')}: font family {match.group('family')!r}")
        line += text.count("\n", position, match.start())
        position = match.start()
        icons.append(
            (match.group("name"), int(match.group("code"), 16), bool(match.group("mirrored")), line)
        )
    declared = len(DECLARATION.findall(text))
    if len(icons) != declared:
        raise Failure(
            f"{SOURCE_FILE} declares {declared} icons, {len(icons)} of them were understood"
        )
    # by code unit, which is the order of std::string_view: the names are ASCII
    icons.sort(key=lambda icon: icon[0])
    for previous, icon in zip(icons, icons[1:]):
        if previous[0] == icon[0]:
            raise Failure(f"{icon[0]} is declared twice")
    for name, _, _, _ in icons:
        if len(name) > MAX_NAME_LENGTH:
            raise Failure(f"{name}: longer than the {MAX_NAME_LENGTH} characters of an entry")
    return icons


def read_codepoints():
    """The upstream names with their code points, per style: {style: {name: code point}}.

    Read from the .codepoints files beside the fonts, which are checked against the pin.
    """
    pinned = pinned_icon_files()
    codepoints = {}
    for style in STYLES:
        path = ICONS_DIR / (pathlib.PurePath(FONT_FILES[style]).stem + ".codepoints")
        if FONT_FILES[style] not in pinned or path.name not in pinned:
            raise Failure(f"{PIN_FILE.name} does not pin {FONT_FILES[style]} and {path.name}")
        if sha256_of(path) != pinned[path.name]:
            raise Failure(f"{path.name} is not the file pinned in {PIN_FILE.name}")
        names = {}
        for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            if not line.strip():
                continue
            fields = line.split()
            if len(fields) != 2:
                raise Failure(f"{path.name}:{number}: not a line 'name code'")
            code = int(fields[1], 16)
            if fields[0] in names and TWICE_UPSTREAM.get((style, fields[0])) != code:
                raise Failure(f"{path.name}:{number}: {fields[0]} is listed twice")
            if not 0 < code <= MAX_CODE_POINT or 0xD800 <= code <= 0xDFFF:
                raise Failure(f"{path.name}:{number}: {code:#x} is not a code point")
            names[fields[0]] = code
        codepoints[style] = names
    return codepoints


def read_list(file_name, sections, columns):
    """The rows of a list beside this script: {section: {name: (further fields)}}.

    A list is text: '#' starts a comment, '[section]' a section, and a row is a name and
    its fields, separated by spaces. Names are sorted inside a section and unique in the
    file.
    """
    path = TOOL_DIR / file_name
    rows = {section: {} for section in sections}
    seen = set()
    section = None
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        line = line.split("#", 1)[0].strip()
        if not line:
            continue
        where = f"{file_name}:{number}"
        header = re.fullmatch(r"\[([a-z-]+)\]", line)
        if header:
            section = header.group(1)
            if section not in rows:
                raise Failure(f"{where}: unknown section {section}")
            continue
        fields = line.split()
        if section is None or len(fields) != columns[section]:
            raise Failure(f"{where}: expected {columns.get(section, 0)} fields in a section")
        name = fields[0]
        if name in seen:
            raise Failure(f"{where}: {name} is listed twice")
        if rows[section] and name < next(reversed(rows[section])):
            raise Failure(f"{where}: {name} is not in sorted order")
        seen.add(name)
        rows[section][name] = tuple(fields[1:])
    return rows


def _style(where, word):
    if word not in STYLES:
        raise Failure(f"{where}: {word} is not a style ({', '.join(STYLES)})")
    return word


def _pixels(where, word):
    if not word.isdigit():
        raise Failure(f"{where}: {word} is not a number of pixels")
    return int(word)


# The sections of aliases.txt
ALIAS_NO_UPSTREAM_NAME = "no-upstream-name"
ALIAS_OTHER_DRAWING = "other-drawing"


def read_aliases():
    """aliases.txt as {name: (section, style, upstream name, pixels of the own name)}.

    The pixels are None in the section no-upstream-name.
    """
    rows = read_list(
        "aliases.txt",
        (ALIAS_NO_UPSTREAM_NAME, ALIAS_OTHER_DRAWING),
        {ALIAS_NO_UPSTREAM_NAME: 3, ALIAS_OTHER_DRAWING: 4},
    )
    aliases = {}
    for name, (style, upstream) in rows[ALIAS_NO_UPSTREAM_NAME].items():
        aliases[name] = (ALIAS_NO_UPSTREAM_NAME, _style(name, style), upstream, None)
    for name, (style, upstream, own) in rows[ALIAS_OTHER_DRAWING].items():
        aliases[name] = (ALIAS_OTHER_DRAWING, _style(name, style), upstream, _pixels(name, own))
    return aliases


def read_reassigned():
    """reassigned.txt as {name: (style, pixels there, pixels in the own style)}."""
    rows = read_list("reassigned.txt", ("equal", "near"), {"equal": 4, "near": 4})
    reassigned = {}
    for section in ("equal", "near"):
        for name, (style, pixels, own) in rows[section].items():
            entry = (_style(name, style), _pixels(name, pixels), _pixels(name, own))
            if (entry[1] == 0) != (section == "equal"):
                raise Failure(f"reassigned.txt: {name} is in the wrong section")
            reassigned[name] = entry
    return reassigned


def read_differing():
    """differing.txt as {name: (class, pixels)}; the class is slight or clear."""
    rows = read_list("differing.txt", ("slight", "clear"), {"slight": 2, "clear": 2})
    return {
        name: (section, _pixels(name, pixels))
        for section in ("slight", "clear")
        for name, (pixels,) in rows[section].items()
    }


def read_near():
    """near.txt as {name: pixels}."""
    rows = read_list("near.txt", ("near",), {"near": 2})
    return {name: _pixels(name, pixels) for name, (pixels,) in rows["near"].items()}


def split_style(name):
    """The style a name's suffix selects, and the name without the suffix."""
    for style in STYLES[1:]:
        if name.endswith("_" + style):
            return style, name[: -len(style) - 1]
    return "regular", name


def number_names(base):
    """The upstream spellings of a name that starts with a spelled number; else none."""
    words = base.split("_")
    if words[0] not in NUMBER_WORDS:
        return []
    number = NUMBER_WORDS[words[0]]
    rest = words[1:]
    if number == 20 and rest and rest[0] in UNIT_WORDS:
        number += NUMBER_WORDS[rest[0]]
        rest = rest[1:]
    if not rest:
        return [str(number)]
    return [str(number) + "_".join(rest), str(number) + "_" + "_".join(rest)]


def rule_glyph(name, codepoints):
    """The glyph of a name by the rules alone: (style, upstream name), or None.

    1. A name with a style suffix that is, as a whole, a name of the regular list is that
       regular icon (insert_chart_outlined, wifi_tethering_error_rounded): the upstream
       name itself ends in the word.
    2. Otherwise the suffix selects the style, and the rest is looked up in that style's
       list: as it is; without the one trailing underscore icons.dart adds to a Dart
       keyword (class_); with its leading number in digits (number_names()).
    """
    style, base = split_style(name)
    if style != "regular" and name in codepoints["regular"]:
        return "regular", name
    names = codepoints[style]
    if base in names:
        return style, base
    if base.endswith("_") and base[:-1] in names:
        return style, base[:-1]
    found = [candidate for candidate in number_names(base) if candidate in names]
    if len(found) > 1:
        raise Failure(f"{name}: both {found[0]} and {found[1]} are upstream names")
    return (style, found[0]) if found else None


def own_glyph(name, codepoints, aliases):
    """The glyph of a name before reassigned.txt: (style, upstream name, how).

    how is "alias" for a name of aliases.txt and "name" for one the rules resolve. A name
    that neither resolves is a failure: no name is dropped and none is guessed.
    """
    ruled = rule_glyph(name, codepoints)
    if name in aliases:
        section, style, upstream, _ = aliases[name]
        if upstream not in codepoints[style]:
            raise Failure(f"aliases.txt: {name}: no {upstream} in the {style} list")
        if (ruled is None) != (section == ALIAS_NO_UPSTREAM_NAME):
            raise Failure(f"aliases.txt: {name} is in the wrong section")
        return style, upstream, "alias"
    if ruled is None:
        raise Failure(
            f"{name}: no upstream name by the rules of rule_glyph(), and no line in aliases.txt"
        )
    return ruled[0], ruled[1], "name"


def resolve(names, codepoints, aliases, reassigned):
    """{name: (style, upstream name, how)} for all names; how also "reassigned"."""
    known = set(names)
    for file_name, listed in (("aliases.txt", aliases), ("reassigned.txt", reassigned)):
        for name in listed:
            if name not in known:
                raise Failure(f"{file_name}: {name} is not a name of {SOURCE_FILE}")
    glyphs = {}
    for name in names:
        style, upstream, how = own_glyph(name, codepoints, aliases)
        if name in reassigned:
            target = reassigned[name][0]
            if how == "alias" or target == style or upstream not in codepoints[target]:
                raise Failure(f"reassigned.txt: {name} cannot be drawn by the {target} file")
            style, how = target, "reassigned"
        glyphs[name] = (style, upstream, how)
    return glyphs


def render(icons, glyphs, codepoints, version):
    commit = pin("MATERIAL3_PIN_ICONS_COMMIT")
    chunks = [[]]
    size = 0
    entries = []
    for name, _, mirrored, line in icons:
        style, upstream, _ = glyphs[name]
        if size + len(name) > MAX_CHUNK_BYTES:
            chunks.append([])
            size = 0
        entries.append(
            f"    {{{codepoints[style][upstream]:#x}, {int(mirrored)}, {len(chunks) - 1}, "
            f"{len(name)}, {size}, {STYLES.index(style)}}},"
            f" // {name}, icons.dart:{line}; {style} {upstream}"
        )
        chunks[-1].append(name)
        size += len(name)
    if len(chunks) > MAX_CHUNKS:
        raise Failure(f"{len(chunks)} arrays of names, an entry can address {MAX_CHUNKS}")

    out = [
        "// SPDX-License-Identifier: BSD-3-Clause AND Apache-2.0",
        f"// Generated by tools/icons/gen_icons.py from {SOURCE_FILE} of material_ui {version}",
        "// and the .codepoints files beside the icon fonts.",
        "// Do not edit: change the script or its lists and run it again (tools/icons/README.md).",
        "//",
        f"// Derived from Flutter's Material library (the package material_ui {version},",
        "// https://github.com/flutter/packages): the names and matchTextDirection flags of the",
        "// constants of its class Icons (icons.dart), one entry each with the line of its",
        "// declaration. Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License.",
        "// The code points are those of the icon fonts of Material Design icons",
        "// (https://github.com/google/material-design-icons, commit",
        f"// {commit}), from the .codepoints",
        "// file of each font. Used under the Apache License 2.0. See THIRD_PARTY_NOTICES.md.",
        "// The Qt integration and all changes are part of this project (BSD-3-Clause, see",
        "// LICENSE).",
        "",
        '#include "icontable_p.h"',
        "",
        "namespace Material3 {",
        "namespace IconTable {",
        "",
        "// The font files, resources of the module; an entry has the index of its file",
        "constexpr const char *const fontFiles[] = {",
        *(f'    "{FONT_FILES[style]}", // {style}' for style in STYLES),
        "};",
        "",
        f"constexpr int fontFileCount = {len(STYLES)};",
        "",
        "// The names in the order of the entries, without separators: an entry has the place and",
        "// the length of its name. Several arrays, because a string literal of MSVC is limited",
        "// to 65,535 bytes.",
    ]
    for index, names in enumerate(chunks):
        out.append(f"static constexpr char names{index}[] =")
        out.extend(f'    "{name}"' for name in names)
        out[-1] += ";"
    out += [
        "",
        "constexpr const char *const nameChunks[] = {"
        + ", ".join(f"names{index}" for index in range(len(chunks)))
        + "};",
        "",
        "// code point, matchTextDirection, array of the name, length of the name, offset of the",
        "// name, font file; sorted by name. The comment has the name, its declaration, and the",
        "// style and name of the upstream glyph.",
        "constexpr Entry entries[] = {",
        *entries,
        "};",
        "",
        f"constexpr int entryCount = {len(entries)};",
        "",
        "} // namespace IconTable",
        "} // namespace Material3",
        "",
    ]
    return "\n".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source_dir", type=pathlib.Path, help="an unpacked material_ui")
    parser.add_argument(
        "--check", action="store_true", help="compare with the file in the repo, write nothing"
    )
    arguments = parser.parse_args()

    try:
        version = checked_source_dir(arguments.source_dir)
        icons = read_icons(arguments.source_dir)
        codepoints = read_codepoints()
        glyphs = resolve(
            [icon[0] for icon in icons], codepoints, read_aliases(), read_reassigned()
        )
        text = render(icons, glyphs, codepoints, version)
    except (Failure, OSError) as failure:
        print(f"gen_icons.py: {failure}", file=sys.stderr)
        return 2

    mirrored = sum(1 for icon in icons if icon[2])
    summary = f"{len(icons)} icons, {mirrored} of them with matchTextDirection"
    relative = OUTPUT.relative_to(REPO)
    if arguments.check:
        current = OUTPUT.read_text(encoding="utf-8") if OUTPUT.is_file() else ""
        if current != text:
            diff = difflib.unified_diff(
                current.splitlines(), text.splitlines(), str(relative), "generated", lineterm="", n=0
            )
            for number, line in enumerate(diff):
                if number == 40:
                    print("...", file=sys.stderr)
                    break
                print(line, file=sys.stderr)
            print(
                f"gen_icons.py: {relative} is not what the source gives; run the script "
                "without --check",
                file=sys.stderr,
            )
            return 1
        print(f"gen_icons.py: {relative} is up to date ({summary})")
        return 0

    # the same bytes on every system
    OUTPUT.write_text(text, encoding="utf-8", newline="\n")
    print(f"gen_icons.py: wrote {relative} ({summary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
