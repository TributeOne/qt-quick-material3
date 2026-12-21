# 0030. Native line height is an opt-in Theme input for Apple's system font

Status: accepted (2026-12-21)

Adds to [0029](0029-native-tracking.md) (native tracking, which it mirrors and stays apart
from), [0026](0026-text-scale.md) (the text scale, which it follows) and
[0009](0009-text-in-whole-pixel-lines.md) (lines of whole pixels).

## Context

The source gives every style of its text theme a line height as a multiple of the font size,
the line heights of the Material type scale: bodyLarge 16 × 1.5, a line of 24 pixels, and
bodyMedium 14 × 1.43, a line of 20 (`typography.cpp`, `englishLike`). Its layout rounds each
line to whole pixels and spreads what the line has beyond the font evenly above and below the
glyphs (`textleading.h`). The style does the same.

The text views of iOS and macOS lay out their lines with the font's own line height: its
ascent, descent and leading for the size. In the system font those lines are much lower than
the Material ones: 18.84 pixels at 16, 16.48 at 14, where Material has 24 and 20. A list row of
the system with a title and a line below it has the two texts about 19 pixels apart from top
to top; the style's ListTile has them 24 apart.

An app that sits beside native apps, or mixes native views with this style's controls, may
want the platform's lines: text blocks as tight as the rest of the system. An app that wants
the source's look does not. The same holds for the spacing, which native tracking (0029)
already makes a choice of the app; the two are separate questions, and either can be wanted
alone.

## Decision

- `Theme.nativeLineHeight` is an input of the theme like `Theme.nativeTracking`: set on an item
  or a window, inherited below it and by popups from their parent item, reset with `undefined`.
  Default `false`. It is independent of `Theme.nativeTracking`; an app sets either or both.
- With it, and only where the first family of a style is Apple's system font by Qt's name for
  it, `.AppleSystemUIFont` (the text theme's own on iOS and macOS, or that name in
  `Theme.fontFamily`), a style's `pixelLineHeight` is the font's own line height for the size
  the font is drawn at, the scaled and rounded one, in place of the multiple. `pixelLineHeightFor()`
  gives the font's own line in the size asked for; `copyWith()` in all three forms and
  `clampTextScale()` keep the input, each copy with the line of its own size.
- With native lines in effect for a tile's title (the title's style has `nativeLineHeight`),
  a ListTile of two lines (a subtitle, not `isThreeLine`) places its texts by baseline
  targets that follow the vertical density v: the title's baseline at 32 + v and the
  subtitle's at 52 + 3v below the top of the content, dense 28 + v and 48 + 3v
  (`ListTileLayout`'s `targetsFollowDensity`). The source has the title's target fixed at 32
  (28) and the subtitle's at 52 + 2v (48 + 2v) in a tile 72 + 4v (64 + 4v) high
  (list_tile.dart:1500-1505, 1620-1625): the middle of the tile moves by 2v and that of the
  targets by v, so the texts stand v lower against the middle than at the density 0, 2 lower
  at -2. The source's own tiles have that shift as well, and keep it without the input. With
  native lines the block of the texts is as tight as in native rows, whose texts are centred,
  and a row at the density -2 (macOS's) looks low beside them. With
  the new targets the middle of the targets moves by 2v as the tile's does, and the block of
  the texts keeps its place against the middle at every density. At 0 the targets are the
  source's. The rule against overlap (both texts move apart by half of it) and the stacking
  between the paddings of texts that do not fit stay the source's, applied to the new
  targets. Tiles of one line (centred anyway) and of three lines (placed from the top) keep
  the source's targets, and without native lines every target is the source's.
- A text that gives a multiple of its own, as `SelectableText` and `MultilineTextField` do
  with `lineHeight`, has a style's line when the multiple is that of any style of the text
  theme: with the input on, the font's own line in its size
  (`TextStyle::pixelLineHeightFor(pixelSize, lineHeight)`). A SelectableText with bodyLarge's
  font and multiple so has the lines of a Label with bodyLarge's font and `pixelLineHeight`,
  19 pixels on macOS, and not 24. A multiple of no style is the app's, and stays its multiple
  of the font size with the input on as well.
- The metrics are `QFontMetricsF`'s `lineSpacing()` of the style's font: ascent, descent and
  leading, which Qt reads of Core Text on iOS and macOS (`CTFontGetAscent`, `CTFontGetDescent`,
  `CTFontGetLeading`), in 64ths of a pixel. They are the metrics that `TextLeading` already
  places the glyphs with, so the line and the place of the glyphs in it come from one source.
  Core Text itself gives the same lines to within 0.02 pixels (below). Unlike the spacing of
  0029 nothing needs to be measured against what Qt draws, so there is no state where it
  cannot tell: the rule is the family alone.
- The line is rounded to whole pixels, half away from zero, as every line of the style is
  (`TextLeading::pixelLineHeight()`, 0009). The rest of the machinery stays as it is: the
  glyphs stand in the middle of the line with even half-leading (`textleading.h`), which with a
  line lower than the font's ascent and descent lets them reach that little beyond it, as the
  source's do; the items stay whole pixels high, and the layouts that add lines keep whole
  numbers. Native text uses the fraction; the rounding moves a line by at most half a pixel.
- `lineHeight` and `fontSize` stay the source's numbers, and `font` is the same as without the
  input: only the line changes. A style's `nativeLineHeight` says whether it is in effect.
- Another first family keeps the multiple: its styles are the same as without the input.

## Consequences

- With the default `false` nothing changes.
- The lines on macOS, measured with `QFontMetricsF` and Core Text (no leading):

  | Size | Styles | Core Text | Qt | Line on | Line off |
  |---|---|---|---|---|---|
  | 57 | displayLarge | 67.131 | 67.109 | 67 | 64 |
  | 45 | displayMedium | 52.998 | 52.984 | 53 | 52 |
  | 36 | displaySmall | 42.398 | 42.391 | 42 | 44 |
  | 32 | headlineLarge | 37.688 | 37.688 | 38 | 40 |
  | 28 | headlineMedium | 32.977 | 32.969 | 33 | 36 |
  | 24 | headlineSmall | 28.266 | 28.266 | 28 | 32 |
  | 22 | titleLarge | 25.910 | 25.906 | 26 | 28 |
  | 16 | titleMedium, bodyLarge | 18.844 | 18.844 | 19 | 24 |
  | 14 | titleSmall, bodyMedium, labelLarge | 16.488 | 16.484 | 16 | 20 |
  | 12 | bodySmall, labelMedium | 14.133 | 14.125 | 14 | 16 |
  | 11 | labelSmall | 12.955 | 12.938 | 13 | 16 |

  On iOS the system font is taller for its size: ascent and descent 15.234 and 3.859 at 16
  pixels, 13.328 and 3.375 at 14 (measured in the original), lines of 19.09 and 16.70, so 19
  and 17. The first baseline of bodyLarge lies 15.55 pixels below the top of its line on
  macOS (18.05 without the input), 15.19 on iOS (17.69); a native text view has it at the
  ascent, 15.47 and 15.23.
- ListTile places its title and subtitle by their baselines (`listtilelayout.cpp`) in a tile
  whose height comes from fixed minimums, not from the texts: a tile of two lines stays 72
  pixels high, or 64 at the vertical density -2, and one of one line 56 or 48. Only the block
  of the texts gets tighter, and stays where the layout puts it. Title top to subtitle top and
  baseline to baseline, against about 19.3 in a native row 64 high:

  | Tile | Off | On, macOS | On, iOS |
  |---|---|---|---|
  | 64, tops | 24 | 19 | 19 |
  | 64, baselines | 21.24 (iOS 21.29) | 16.74 | 17.29 |
  | 72, tops | 24 | 22.26 | 21.71 |
  | 72, baselines | 21.24 (iOS 21.29) | 20 | 20 |

  The iOS numbers are computed from the measured metrics above. Below 0 the texts of two lines
  stay where they are at 0 against the tile's middle (above): on macOS the middle between the
  top of the title's capitals and the subtitle's baseline lies 0.37 below the middle of the
  tile at every density from -4 to 2, where the source's targets put it 2.37 below at -2 and
  0.63 above at 1. Dense tiles keep their own 1.42 of the density 0. At large text scales
  the texts stack between the paddings where they do not fit, as without the input: at the
  scale 23/17 a tile of two lines is 64 high at -1 to -4.
- What derives a height from a line moves with it, as it would with another font: a `Label`
  of several lines, a `SelectableText` with a style's multiple, a text field's input line (iOS: 56 to 51), its helper
  text and a `MultilineTextField`, the title and content of a dialog (an AlertDialog of one
  line each: 188 to 180), a SnackBar of one line (48 to 44), a MaterialBanner (100 to 96), a
  Tooltip on macOS (25 to 24). What has fixed heights does not move: the buttons at the text
  scale 1 (their least height is higher than their label's line), NavigationBar, AppBar,
  TabButton, MenuItem, SearchBar. At large text scales a button whose label's line is higher
  than its least height gets lower with the line (a TextButton at the scale 2 and the density
  -2: 40 to 33).
- What follows the text scale and not the line stays: the paddings and the gap of the buttons
  (`ButtonGeometry.scaledPadding()`, `iconSpacing`), the dialog's `paddingScale` and the room of
  a text field's floating label, which take the font size and `Theme.textScale`.
- Known limit: the line is the font's own for the size, rounded; native text keeps the
  fraction, so a line here is up to half a pixel higher or lower (bodyMedium on macOS 16 where
  native text has 16.48).
- Known limit: the line is that of the system font, also for glyphs that come from another
  font. Native text views give such a line the height of the tallest font in it: Core Text's
  line of 16 pixels is 22.03 in Thai (Thonburi), 19.88 in Arabic (SF Arabic), and 18.84 for
  Japanese and 18.85 with emoji, as in Latin; here every line is 19. Measured in a window on
  macOS, two lines of bodyLarge (a Label) and a tile 64 high with title and subtitle, the least
  gap between the ink of the two lines (without the input in brackets): Latin and Japanese 4.5
  (9.5), Arabic 3 and 2 in the tile (8 and 6.5), Thai with stacked marks 0.5 and 0 (5.5 and 5),
  emoji 0 and -0.5 (5 and 4). Glyphs of Thai and emoji touch, and in the tile the edge pixels
  of two emoji overlap by half a pixel, as they do in native views, whose line for emoji is no
  higher; nothing is clipped, as the texts do not clip. A line per text, as high as the
  tallest font laid out in it, would need every text item to measure its own text.
