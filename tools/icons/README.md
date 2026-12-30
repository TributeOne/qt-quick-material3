# icons

The icons have the names of the source, the constants of the class `Icons` in
`lib/src/icons.dart` of the package `material_ui`, and are drawn with the four font files
of [Material Design icons](https://github.com/google/material-design-icons) in
`src/material3/icons/`. Both are pinned in `cmake/SourcePin.cmake`. The tools here decide
and check which glyph draws which name
([decision 0014](../../docs/decisions/0014-icon-fonts-from-material-design-icons.md)).

| File | What |
|---|---|
| `gen_icons.py` | Writes the table of icon names, `src/material3/icons/icontable.cpp` |
| `aliases.txt` | Names whose drawing has another name upstream (25) |
| `reassigned.txt` | Names drawn by the font file of another style than their own (177) |
| `near.txt` | Names whose glyph is near the original's drawing, 1 to 12 pixels (73) |
| `differing.txt` | Names whose upstream glyph is another drawing, slight or clear (39) |
| `check_lists.py` | Checks the table against the lists and the pinned numbers |
| `check_drawings.py` | Measures every icon against the original's font and checks the lists |
| `gen_symbols.py` | Writes the table of the names of Material Symbols Rounded, `symboltable.cpp` |
| `symbol_aliases.txt` | Names of the source with another name there, or with none |
| `make_symbol_fonts.py` | Makes the two font files of Material Symbols Rounded |

The lists are text: `#` starts a comment, `[section]` a section, and a row is a name and
its fields. Each says in its header what it is and why. `aliases.txt` is written by hand;
the other three are written by `check_drawings.py --write` and reviewed. The table is
checked into the repository and never edited by hand.

## The glyph of a name

The table has one entry per name: its `matchTextDirection` flag and the line of its
declaration from `icons.dart`, and its glyph, a font file and a code point from that
file's `.codepoints` list. A code point means a glyph in its file only. `gen_icons.py`
finds the glyph in this order:

1. A line of `aliases.txt` names the style and the upstream name.
2. A name that ends in the word of a style and is, as a whole, a name of the regular list
   is that regular icon: `insert_chart_outlined`, `wifi_tethering_error_rounded`.
3. Otherwise the suffix `_outlined`, `_rounded` or `_sharp` selects the style, no suffix
   the regular one, and the rest is looked up in that style's list: as it is; without the
   trailing underscore of a Dart keyword (`class_` is `class`); with its leading number in
   digits (`eight_k` is `8k`, `six_ft_apart` is `6_ft_apart`, `twenty_four_mp` is `24mp`,
   `threesixty` is `360`).
4. A line of `reassigned.txt` replaces the style: the same upstream name in another font
   file.

A name that is found by nothing stops the script. The upstream regular list has one name
twice, `flourescent`; the script says which code point it takes and stops at any other.

## Running

Python 3.10 or later. `gen_icons.py` and `check_lists.py` need the standard library only.
`<material_ui>` is the directory of the unpacked package, the one that holds its
`pubspec.yaml`; the archive's address and checksum are in `cmake/SourcePin.cmake`.

```sh
tools/icons/gen_icons.py <material_ui>            # rewrites src/material3/icons/icontable.cpp
tools/icons/gen_icons.py --check <material_ui>    # fails when the file is not what a run gives
tools/icons/check_lists.py                        # the table, the lists and the numbers agree
```

`gen_icons.py` refuses a package of another version than the pinned one, a declaration in
`icons.dart` it does not understand and a `.codepoints` list that is not the pinned file.
Two runs give the same bytes.

## Measuring the drawings

`check_drawings.py` draws, for every name, the glyph of the original's icon font and
upstream glyphs, white on black at 96 pixels into an image of 128 by 128 pixels, and
counts the pixels whose gray values are at least 64 of 255 apart: 0 is equal, 1 to 12
near, more than 12 differs. From that it derives `reassigned.txt`, `near.txt` and
`differing.txt`, verifies `aliases.txt`, and fails when a list is not what it measured or
when a differing name has a pixel-equal glyph anywhere upstream. Its docstring has the
rules.

It needs two things that are not in the repository:

- The original's icon font: `MaterialIcons-Regular.otf` of the Flutter SDK at the version
  in `cmake/SourcePin.cmake`, in the SDK's directory
  `bin/cache/artifacts/material_fonts/`. The script accepts only the file with the
  checksum pinned there. It reads the file where it is; do not copy it into the
  repository.
- The Python package Pillow, built with FreeType. The numbers of pixels depend on the
  rasterizer: the lists were made with Pillow 13.0.0 and FreeType 2.14.3, and the script
  prints the versions it runs with.

```sh
tools/icons/check_drawings.py <material_ui> --font <MaterialIcons-Regular.otf>
tools/icons/check_drawings.py <material_ui> --font <MaterialIcons-Regular.otf> --write
```

Without `--font` the file is the one the environment variable
`MATERIAL3_SOURCE_ICON_FONT` names. Without a font or without Pillow the script prints a
line that starts with `Skipped:` and exits with the code 77.

## Material Symbols Rounded

The second set of icons (`Theme.iconSet`,
[decision 0038](../../docs/decisions/0038-material-symbols-rounded-as-a-second-icon-set.md)).

```sh
tools/icons/gen_symbols.py                        # rewrites src/material3/icons/symboltable.cpp
tools/icons/gen_symbols.py --check                # fails when the file is not what a run gives
tools/icons/make_symbol_fonts.py <variable font>  # rewrites the two font files
tools/icons/make_symbol_fonts.py --check <variable font>
```

`gen_symbols.py` needs the standard library only. `make_symbol_fonts.py` runs with
[uv](https://docs.astral.sh/uv/), which fetches the packages at the versions in its head, and
needs `variablefont/MaterialSymbolsRounded[FILL,GRAD,opsz,wght].ttf` of the pinned commit; it
accepts only the file with the checksum in `cmake/SourcePin.cmake`. Two runs give the same
bytes.

## The tests

| CTest entry | Runs | Needs |
|---|---|---|
| `icons/lists` | `check_lists.py` | nothing from outside |
| `icons/symbols` | `gen_symbols.py --check` | nothing from outside |
| `icons/table` | `gen_icons.py --check` | the source |
| `icons/drawings` | `check_drawings.py` | the source, the original's icon font, Pillow |

The source is given when the build is configured, the font when the tests run. A test
that lacks what it needs is reported as skipped.

```sh
cmake -B build-macos -DMATERIAL3_SOURCE_DIR=<material_ui>
MATERIAL3_SOURCE_ICON_FONT=<MaterialIcons-Regular.otf> \
  ctest --test-dir build-macos -R icons/ --output-on-failure
```

CTest runs the scripts with the Python interpreter CMake found; Pillow has to be
installed for that one, or be on its `PYTHONPATH`.

## When a pin moves

The source and the fonts move independently: `material_ui` has versions, the fonts a
commit, and the original's font belongs to a version of the Flutter SDK.

1. Change `cmake/SourcePin.cmake`; for the fonts, replace the files in
   `src/material3/icons/` and their checksums.
2. Run `gen_icons.py`. A new name that resolves by nothing stops it: find its glyph and
   add a line to `aliases.txt`, or extend the rules.
3. Run `check_drawings.py --write` against the original's font of the new version and
   review what changed in the three lists. A differing name with an equal glyph under
   another upstream name is reported: it becomes a line of `aliases.txt`.
4. Run `gen_icons.py` again, since `reassigned.txt` decides font files, and
   `check_drawings.py` once more without `--write`.
5. Change the numbers in `check_lists.py`, in `tests/auto/icons/tst_icondata.cpp` and in
   the table above, and write down what changed in a decision record.
