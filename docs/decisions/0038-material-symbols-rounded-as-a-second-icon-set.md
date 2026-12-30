# 0038. Material Symbols Rounded as a second set of icons

Status: accepted (2026-12-30)

## Context

The icons of the style are the source's, drawn with the fonts of Material Icons
([0014](0014-icon-fonts-from-material-design-icons.md)). An app that wants the newer round
symbols of the same repository, outlined, and filled for what is selected, could set names
of its own, but not those of the icons the style's parts set themselves: the arrows, the close
button, the check mark of a menu. The source has no such set.

Material Symbols are published as a variable font with the axes fill, weight, grade and
optical size, 15 MB for the round ones.

## Decision

- `Theme.iconSet` chooses the set, inherited like every value of `Theme`:
  `Theme.MaterialIcons`, the default, or `Theme.MaterialSymbolsRounded`. `Icon` reads it, so it
  reaches every icon, and it can change while the app runs. With the default nothing is drawn
  otherwise than before.
- The names stay the source's. In the second set the style in a name counts nothing: every icon
  is outlined. The suffix `_filled` fills it. With Material Icons a name with that suffix that
  the source does not have is the icon without it, so an app can use one name for both sets.
- The names of Material Symbols work there too, for an app that does not switch back. The source
  says nothing about their direction: a name that is not the source's (`arrow_back_2`) is not
  mirrored in a right-to-left layout.
- Where the source's names differ from those, a name is found by the one it has upstream, by the
  code point it shares with another name in the lists of Material Icons, or by a line of
  `tools/icons/symbol_aliases.txt`. For 21 names, most of them brands, there is no symbol: they
  keep the glyph of the round font of Material Icons. A test goes through every name.
- The fonts are two files of one instance each (weight 400, grade 0, optical size 24; fill 0
  and 1) that `tools/icons/make_symbol_fonts.py` makes from the variable font. The variable font
  cut down to its fill axis is smaller, 1.2 MB, and was tried first: its filled glyphs are
  contours that overlap, and Qt Quick, which draws text on the graphics card with distance
  fields, leaves holes in them (Qt 6.11.3, Metal). The software renderer does not, so a test
  offscreen says nothing about it. The script unites the contours. The two files need names
  of their own, the PostScript name included: with one name for both, one file's glyphs were
  drawn for the other's.
- `AnimatedIcons.PlayPause` follows the set: with the symbols its corners are round, its ends are
  the filled glyphs `play_arrow` and `pause`, and the motion between them is the source's. A
  sharp sign beside round icons would be the one that does not fit.
- `AnimatedIcons.PlayPauseMorph` is a second motion between the same ends, in both sets: the
  triangle parts at a line into the two bars, and nothing turns. The source has no such icon.
- The fonts are part of the library only with the CMake option `MATERIAL3_SYMBOLS_ROUNDED`, on when
  the project is built on its own and off inside another one. Without them the second set draws
  every icon with the round font of Material Icons, but for 39 names it does not draw, which keep
  their own font, and warns once. A name that only Material Symbols have is unknown there.

## Consequences

- 1.8 MB more in an app that asks for them, and nothing in one that does not but the table of
  the names.
- The check mark of a `CheckBox` is no glyph and does not follow the set.
- The two files are changed files of an Apache-2.0 work: `THIRD_PARTY_NOTICES.md` and the
  description in each file's name table say what was changed.
- Moving the pin of the fonts: the variable font's and the list's checksums, then
  `make_symbol_fonts.py`, `gen_symbols.py` and the checksums of the two files.
