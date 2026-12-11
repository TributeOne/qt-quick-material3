# 0005. Icons: the Material Icons font

Status: superseded by 0014

## Context

Material has two icon sets: Material Icons, a font with one glyph per icon and style, and
the newer Material Symbols, a variable font. The original library draws its icons with
Material Icons (`MaterialIcons-Regular.otf`) and names them in its `icons.dart`. The
port is compared with images of the original, icons included.

## Decision

- The icon font is the one the original uses: `MaterialIcons-Regular.otf`, at the checksum
  in `cmake/SourcePin.cmake`. Not Material Symbols.
- The table of icon names is generated from the source's `icons.dart` at the pinned
  version, not written by hand.

## Consequences

- An icon looks exactly as in the original, and an icon name of the original is an icon
  name here.
- The font file is the unchanged one of the Flutter SDK at the pinned version (its
  `material_fonts` artifact). The license text the SDK ships beside it, Creative Commons
  Attribution 4.0 International, is reproduced unchanged in
  `src/material3/icons/MaterialIcons_LICENSE.txt`. `THIRD_PARTY_NOTICES.md` has what is
  known about the font ([decision 0004](0004-license-bsd-3-clause.md)).
- Icons that exist only in Material Symbols are not available. An app brings them as its
  own images or fonts.
