# 0009. Text: the window carries the default style, lines are whole pixels, glyphs are placed by even leading

Status: accepted (2026-12-11)

## Context

In the source, text without a style of its own has the text theme's `bodyMedium`, and
every style gives the height of a line as a multiple of the font size. The source's
layout rounds the height of every line to whole pixels and spreads what a line has beyond
the font's ascent and descent evenly above and below the glyphs.

Qt Quick differs in each point. A font is inherited by controls from their window, a
plain `Text` inherits nothing, and a color and a line height are not part of a font. A
proportional line height multiplies the font's own line height, not the font size. And
the glyphs of a line stand at its top, with the rest below them.

## Decision

- The style's `ApplicationWindow` carries the font of `bodyMedium`. Controls and popups
  inherit it, those of a fallback style too.
- `Label` adds what a font does not hold: the color and the line height.
- A line height is given in pixels (`Text.FixedHeight`), the product of the font size and
  the source's multiple rounded to whole pixels: a style's `pixelLineHeight`.
- The glyphs are moved to where the source has them by two paddings that the singleton
  `TextLeading` computes from the metrics of the font. The rules are cited in the code,
  with file and line in Skia's paragraph layout and in Qt Quick
  (`src/material3/typography/textleading.h`).

## Consequences

- A `Label` in a window of this style is `bodyMedium` without further ado; another style
  is set as a whole, `font` and `lineHeight` together.
- A plain `Text` gets nothing of this. A control that draws text with a `Text` of its
  own sets the font, `Text.FixedHeight`, the line height and the two paddings.
- Known remaining differences, listed with their measures in
  `src/material3/typography/textstyle.h`: letter spacing in 64ths of a pixel; the place
  of the glyphs computed from the rounded line height (at most 0.1 pixels in the fifteen
  styles); the `baselineOffset` of a text aligned to the center or the bottom of its own
  item; glyphs a font lacks; only the geometry for scripts like the Latin one.
