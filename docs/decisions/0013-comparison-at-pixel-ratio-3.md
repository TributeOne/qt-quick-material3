# 0013. The image comparison runs at the device pixel ratio 3

Status: accepted (2026-12-11)

## Context

The reference images are made by `flutter test` (`tools/golden/README.md`). A test sets
the pixel ratio of its view (`tester.view.devicePixelRatio`), and the framework lays out
and paints with that value. The engine does not learn of it:

- `flutter_tester`, the program `flutter test` runs, sets the metrics of its view once,
  to a device pixel ratio of 3.0 and a size of 2400 x 1800
  (`engine/src/flutter/shell/testing/tester_main.cc:80-98` of the framework at the
  version in `cmake/SourcePin.cmake`).
- The setter of the test view changes the framework's value only
  (`packages/flutter_test/lib/src/window.dart:1046-1048`).
- `Canvas.drawShadow` takes the pixel ratio from the engine's metrics, not from the
  canvas (`engine/src/flutter/lib/ui/painting/canvas.cc:644-654`), and the height of the
  surface that casts the shadow is that ratio times the elevation
  (`engine/src/flutter/display_list/skia/dl_sk_dispatcher.cc:353`).

So a reference image made at any ratio other than 3 has shadows that belong to another
ratio. The first reference images were made at 2: their spot shadows were offset and
blurred 1.5 times as far as on a screen with the ratio 2. Measured on the scenes
`elevation/level_1` to `level_5` in the light theme, down the middle column below the
surface, the largest channel distance between the reference and the model of
`src/material3/shadow/physicalshadow.cpp` was 12.9 to 13.7 of 255 with the height
2 x elevation and 0.4 to 1.0 with the height 3 x elevation.

On a device the engine's ratio is the screen's, and the original agrees with itself. The
mismatch exists in the test program only. It has no switch for its pixel ratio.

The options: make the reference images at 3, where the framework and the engine agree;
or keep 2 and correct the shadows on one side of the comparison, which would compare
something neither side draws on a screen.

## Decision

- Every scene of the image comparison is made and captured at the device pixel ratio 3,
  on both sides: the reference generator sets the ratio of its view to 3, and the capture
  program draws its window at 3.
- The style is not changed for it. `ElevationShadow` takes the pixel ratio of the screen
  it is on, as the engine does on a device.

## Consequences

- A capture has to run on a screen (or a platform plugin) that reports the ratio 3:
  `ElevationShadow` reads `Screen.devicePixelRatio`. A capture that scales its output
  without the screen reporting it gets the shadows of another ratio.
- The numbers of record 0008, the original in its two renderers, were measured on
  reference images made at 2; they are measured again at 3 before a tolerance is derived
  from them.
- Nothing else in the style depends on the pixel ratio: lines of text are rounded to
  whole logical pixels as in the source's layout, the size of an icon is a whole number
  of logical pixels, and the antialiased edge of the state layer is one device pixel wide
  at any ratio.
- If the test program's ratio changes with a new version of the framework, the pin moves
  and this record is read again.
