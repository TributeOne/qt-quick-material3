# 0006. Colors: the baseline schemes by default, seed schemes through a copy of material-color-utilities

Status: accepted (2026-12-11)

## Context

The original has two sources of colors. Without further input its theme uses two fixed
color schemes, light and dark, with the primary color `#6750A4`. Given a seed color it
computes a scheme with the package `material_color_utilities`.

That computation (the HCT color space, tonal palettes, dynamic schemes) is thousands of
lines of numerics. Google publishes it in several languages, among them C++. The options
were: port the Dart package by hand, fetch the C++ implementation when the build
configures, or keep a copy of the C++ implementation in the repository.

Measured: the C++ implementation at the pinned commit gives the same colors as the Dart
package at the version the source depends on (both in `cmake/SourcePin.cmake`). The
reference data of the test `color/colorscheme` is 504 schemes computed with the Dart
package (7 seed colors, light and dark, 4 contrast levels, the 9 variants), with the 46
roles of this project's color scheme each, and the copy computes every one of the 23,184
values exactly.

## Decision

- The default is the source's fixed baseline schemes, light and dark.
- A scheme from a seed color (`Theme.colorSchemeSeed`) is computed with Google's C++
  material-color-utilities, at the commit in `cmake/SourcePin.cmake`.
- That code is a copy in the repository, under `third_party/`. It is not fetched by the
  build and not ported again from Dart.
  - Upstream has no build files that fit, so a fetched copy would need a patch step.
  - A nested fetch plus a patch step is one more thing that fails in an iOS build and in
    an app that itself fetches this repository.
  - A hand port would have to prove what the measured copy already has.

## Consequences

- The colors of a seed scheme are the original's, to the bit, as long as the pins of both
  sides belong together.
- The test `color/colorscheme` holds that, with the data in
  `tests/auto/color/data/seed_schemes.csv`, which `tools/color_reference` makes.
- The copy is under the Apache License 2.0
  ([decision 0004](0004-license-bsd-3-clause.md)); it lies apart from the project's own
  code, with its license, and changes to it are marked.
- Moving to a newer version of the source means checking which version of the color
  package it depends on, and comparing again.
