# polygon_reference

Writes what the original gives for its shapes, for morphs between them and for its loading
indicator. The output is the reference that the port of them is tested against: `RoundedPolygon`,
`Morph` and `MaterialShapes` in `src/material3/polygon/` and what `LoadingIndicator` paints in
`src/material3/loadingindicator/`. Its tables stand in three tests, which compare number by
number:

| Test | Tables |
|---|---|
| `polygon/roundedpolygon` (`tests/auto/polygon/tst_roundedpolygon.cpp`) | `shapes`, `shapecubics`, `featurecubics`, `normalized` |
| `polygon/morph` (`tests/auto/polygon/tst_morph.cpp`) | `morphs`, `morphcubics` |
| `loadingindicator/loadingindicatormotion` (`tests/auto/loadingindicator/tst_loadingindicatormotion.cpp`) | `poses` |

The program calls the Material library's `RoundedPolygon`, `Morph`
(`shapes/rounded_polygon.dart`, `shapes/morph.dart`), `MaterialShapes` (`material_shapes.dart`)
and `LoadingIndicator` (`loading_indicator.dart`) and writes down what they answer. It repeats
one thing of the original, the eleven lines of `LoadingIndicator._rotate`
(`loading_indicator.dart:273-283`), which is private: the first shape of the determinate
indicator is the circle turned by it, and the tables of the shapes and the morphs have that
shape. The table of the poses is the widget's own and holds what follows from it. The shapes
need the engine's `dart:ui`, so the program is a test file, run by `flutter test`, as
`tools/spring_reference` is.

| File | What |
|---|---|
| `test/polygon_reference_test.dart` | The shapes, the morphs and the moments; writes `build/polygon_reference.txt` |
| `paste_reference.py` | Puts that file's tables between the marker lines of the three tests |
| `pubspec.yaml`, `pubspec.lock` | The package `material_ui` at the pinned version, on the pinned Flutter SDK |

## What it writes

Seven tables, each as the rows of an array in C++, between marker lines
`polygon_reference: <table> begin` and `polygon_reference: <table> end`:

- `shapes`: for each of the 35 shapes of `MaterialShapes`, in the order of
  `MaterialShapes.all`, and for eleven others: a name, its features as letters (`E` an edge,
  `C` a convex corner, `c` a concave one), where its curves begin in `shapecubics` and how
  many they are, its center, and its bounds, its approximate bounds and its largest bounds.
  The others, named `x ...`, go the ways of making a shape that the catalog does not go or
  goes with other arguments: a plain polygon, a rounded one off the origin, the default
  circle, a rectangle with more rounding than it has room for, a star with another rounding
  of its inner corners, pills, pill stars, the turned circle of the loading indicator and a
  pentagon that is not normalized. The test in C++ makes each of them again under its name
  (`tests/auto/polygon/polygoncases.h`).
- `shapecubics`: the curves of every shape, eight numbers each: the first anchor, the two
  control points, the second anchor.
- `featurecubics`: for three shapes the curves of each feature, which are not those of the
  shape: a shape leaves out the curves of no length and begins in the middle of its first
  corner.
- `normalized`: every shape normalized: the number of its curves, its center, its bounds and
  its largest bounds.
- `morphs`: for 22 morphs a name, the names of its two shapes, whether both are normalized
  first, where its curves begin in `morphcubics` and how many there are at one progress, and
  the bounds and the largest bounds of the morph. The seven morphs of the indeterminate
  loading indicator and the one of the determinate indicator, normalized as the indicator
  normalizes them; eight between other shapes as they are, among them shapes of other sizes
  and with concave corners; one from a shape to itself; and five between shapes whose
  corners have the very same distance more than once (the bun and the puffy with the
  triangle, the clover of eight leaves with the puffy diamond, the pixel circle with the
  sunny). Which corners are mapped there depends on the order in which the sort of a Dart
  list leaves equal entries: a sort that keeps them in their order gives other curves for
  each of the five, so they are what tells the port of that sort
  (`src/material3/polygon/morph.cpp`) from any other.
- `morphcubics`: for every morph its curves at the progress 0, 0.25, 0.5, 1 and 1.0625, in
  that order. The last is beyond the end, where the spring of the loading indicator carries a
  morph.
- `poses`: what the painter of a `LoadingIndicator` asks of its canvas at a moment or for a
  value: a name, the microseconds since the indeterminate animation began (for a determinate
  indicator its value times a million), the size of the indicator, the rotation in radians,
  the scale, the center of the path's bounds, which the painter moves to the middle, and
  those bounds. The widget is built and pumped with the test clock, and its painter is
  given a canvas that records.
  - `indeterminate`: 30 moments from 0 to 61 s: frames of 120 and 60 a second, the end of
    the first morph to the microsecond before and after, the end of the seven morphs and of
    a turn;
  - `indeterminate 96 by 64`: a contained indicator of another size that is no square;
  - `indeterminate custom`, `determinate custom`: with three shapes of its own;
  - `determinate`: ten values, two of them beyond the range;
  - `after 0.7`: indeterminate after the value 0.7, which goes on from the turn of that
    value; `after 0.7 and 700 ms`: given other shapes 700 ms later, which begins again from
    the turn it has.

Numbers are printed as Dart prints a double, the shortest text that reads back as the same
double, so the C++ compiler reads the original's values bit by bit. The bounds of a path and
their center are numbers of single precision, as the engine keeps a path's points.

## Regenerating the tables

Needs the Flutter SDK at the pinned version (`MATERIAL3_PIN_FLUTTER_VERSION` in
`cmake/SourcePin.cmake`); `pubspec.yaml` refuses another one. Below, `flutter` is its
executable.

```sh
cd tools/polygon_reference
flutter pub get
flutter test
python3 paste_reference.py
```

`git diff` then shows what changed. With the same versions nothing does. After a change of a
pin, set the versions in `pubspec.yaml`, compare the files of `src/material3/polygon/` and
`src/material3/loadingindicator/loadingindicatormotion.cpp` with the lines of the new source
they name, and regenerate.

A number can differ in its last digits on another machine: the original computes with the
`sin`, `cos` and `atan2` of the system's C library. The tests allow for that and say by how
much (`tests/auto/polygon/polygoncases.h`). The tables in the repository were written on macOS
on arm64, where the port gives every number of them bit by bit, and there the tests allow
nothing: a difference in a last digit fails. Should a later system's C library answer
otherwise, regenerate the tables there.
