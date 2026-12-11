# 0016. A divider is one logical pixel thick; only a thickness of 0 is a hairline

Status: accepted (2026-12-11)

## Context

A divider could be one device pixel or one logical pixel thick. On a screen with a pixel
ratio of 3 the two differ by a factor of three, and both readings of "a thin line" are
common.

The source decides it. Its Material 3 defaults give a divider the thickness 1.0
(`generated/divider_defaults_m3.g.dart`, the constructor of `_DividerDefaultsM3`), which
is a logical pixel. A thickness of 0 is a border side of the width 0
(`divider.dart:189-204`), which the framework strokes with a stroke width of 0
(`painting/box_border.dart:683-688, 741`, `painting/borders.dart:894, 938-947` of the
framework at the version in `cmake/SourcePin.cmake`) and documents as a line of one
physical pixel (`painting/borders.dart:113-114`). The reference images agree: the line of
`divider/horizontal` measures 1 logical pixel.

## Decision

- `Divider` and `VerticalDivider` have `thickness: 1`, in logical pixels, antialiased
  like the source's paint.
- A `thickness` of 0 draws a hairline: one device pixel (`1 / Screen.devicePixelRatio`),
  not antialiased, without a corner radius (the source ignores the radius there in
  release mode and asserts in debug mode).

## Consequences

- On a screen with the pixel ratio 1 a divider at a half pixel position covers two rows
  at half strength, as in the original.
- No reference image shows the hairline. The original's renderer may antialias a
  hairline on a pixel boundary over two rows; the port draws exactly one row. This is not
  measured.
