# 0029. Native tracking is an opt-in Theme input for Apple's system font

Status: accepted (2026-12-21)

Adds to [0026](0026-text-scale.md) (the text scale, which it follows) and
[0010](0010-theme-propagation-and-popups.md) (inherited inputs).

## Context

Apple's system font brings a spacing of its own for every size, its table `trak`: at 16 pixels
every glyph is 0.31 pixels narrower, at 32 pixels 0.41 wider. Native apps of iOS and macOS draw
it once, as Core Text does, and add no spacing of their own.

The source draws without it: its engine turns it off (Skia, the revision of flutter 3.47.9:
`src/utils/mac/SkCTFontCreateExactCopy.cpp`, `add_notrak_attr`), and the styles add the letter
spacing of Material 3 (bodyLarge 0.5, bodyMedium 0.25). The style follows the source: it takes
away what Qt 6.11.3 draws of the font's spacing, which is twice, once in Core Text's advances
and once from HarfBuzz (`systemtracking_p.h`), and draws the spacing of Material 3. The result is
the source's widths, and those are wider than a native app's: at 16 pixels about 0.8 pixels per
glyph, "Supporting text" in bodyLarge 124.59 pixels where Core Text draws 112.16.

An app that sits beside native apps, or mixes its own native views with this style's controls,
may want the platform's spacing: text that sets as tightly as the rest of the system, and the
same widths in both kinds of views. An app that wants the source's look does not.

The two copies of the font's spacing that Qt draws can be told apart: Core Text adds the one for
the size in pixels, HarfBuzz the one for the size in points that Qt gives the font, and both are
measured for their size. Taking exactly one away is therefore clean at every size and weight.

## Decision

- `Theme.nativeTracking` is an input of the theme like `Theme.textScale`: set on an item or a
  window, inherited below it and by popups from their parent item, reset with `undefined`.
  Default `false`.
- With it, and only where the first family of a style is Apple's system font by Qt's name for
  it, `.AppleSystemUIFont`, the styles of `Theme.textTheme` draw no letter spacing of Material 3
  and the font's own spacing exactly once, for the size the font is drawn at, the scaled one.
  That family is the text theme's own on iOS and macOS; an app that names it in
  `Theme.fontFamily` gets native tracking too, and with it the font's own optical size, as every
  family an app sets has. What the style adds depends on what Qt draws: where it draws both
  copies, the shaper's is taken away; where only Core Text's, nothing; where only the shaper's,
  the difference between the font's spacing for the size in pixels and the shaper's for the size
  in points, which is nothing where a point is a pixel; where none, the font's spacing.
- Where the measuring cannot tell what Qt draws, native tracking is off: the styles are the ones
  without it and their `nativeTracking` is `false`, so that the text never gets an unknown
  spacing in place of the source's.
- A style's `letterSpacing` stays the source's number; its `font` has what is drawn, and its
  `nativeTracking` says whether native tracking is in effect. A spacing a component gives to
  `copyWith(fontSize, fontWeight, letterSpacing)` is drawn on top of the font's own; copies of
  another size and `clampTextScale()` keep both.
- Another first family, the platform's on Android, Linux and Windows or any other an app sets
  with `Theme.fontFamily`, keeps the spacing of Material 3: its styles are the same as without
  the input.

## Consequences

- With the default `false` nothing changes: the widths stay the source's, as
  `tst_systemtracking` `widthsOfTheSource` pins them.
- Measured on macOS, "Supporting text" in the style's fonts:

  | Style | Off | On | Core Text |
  |---|---|---|---|
  | bodyLarge (16 px) | 124.59 | 112.41 | 112.16 |
  | bodyMedium (14 px) | 105.97 | 100.34 | 99.98 |

  The rest between on and Core Text is the kerning of the large shapes that Qt takes for every
  size, up to 0.3 % (a known difference of the README). `tst_systemtracking` `nativeWidths`
  holds all fifteen styles of iOS and macOS to Core Text's width within that.
- Known limit: the optical size stays pinned as in the source. The source draws the seven large
  styles on iOS in the shapes for 29 points and every style on macOS in those for 17
  (`typography.cpp`, `opticalSizeOf()`); native text takes the shapes of its own size. For the
  small styles the two are the same, as the font has no shapes below 17. For the large ones they
  are not: displayLarge on macOS is 421.55 pixels with native tracking and 420.43 in Core Text
  with the same shapes, but 370.61 in Core Text with the shapes of its own size. Native tracking
  is the spacing and nothing else; native shapes would be another decision.
- A component that sets `font.letterSpacing` itself, as the text selection toolbars' buttons do,
  replaces the style's spacing with or without the input.
