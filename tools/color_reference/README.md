# color_reference

Prints the color schemes that the source's `ColorScheme.fromSeed` gives for a list of seed
colors. The output is the reference that `ColorScheme::fromSeed` of this project is tested
against: `tests/auto/color/data/seed_schemes.csv`, read by the test `color/colorscheme`
(`tests/auto/color/tst_colorscheme.cpp`), which compares every value exactly.

The source's `ColorScheme` needs the Flutter framework to run. Its `fromSeed` does two
things on top of the Dart package `material_color_utilities`: it picks the scheme class for
the variant and it maps the package's dynamic colors to its roles. This program repeats
those two places (`bin/color_reference.dart` names the lines) on the package alone, so it
runs with plain Dart. The package is pinned in `pubspec.yaml` and `pubspec.lock` to the
version the source depends on (`MATERIAL3_PIN_COLOR_UTILITIES_DART_VERSION` in
`cmake/SourcePin.cmake`).

## What it prints

CSV with one header line, then one line per scheme: 7 seed colors (the baseline primary
`FF6750A4`, a blue, a red, a green, black, white, a brown), light and dark, the contrast
levels 0.0, 0.5, 1.0 and -1.0, and the nine variants of `DynamicSchemeVariant`: 504 lines.
The columns are `seed`, `brightness`, `contrastLevel`, `variant` and then every role
`ColorScheme.fromSeed` fills, in the order of the source, as `AARRGGBB`. The last three
roles (`background`, `onBackground`, `surfaceVariant`) are deprecated in the source and not
part of this project's `ColorScheme`; the test skips exactly these.

## Regenerating the data

Needs Dart 3.5 or later on the `PATH`. The data in the repository was generated with the
Dart that the pinned version of the Flutter framework brings (`MATERIAL3_PIN_FLUTTER_VERSION`
in `cmake/SourcePin.cmake`).

```sh
cd tools/color_reference
dart pub get
dart run bin/color_reference.dart > ../../tests/auto/color/data/seed_schemes.csv
```

`git diff` then shows what changed. With the same package version nothing does, whatever
the version of Dart. After a change of the pinned source, set the package version in
`pubspec.yaml` to the one the new source depends on, compare `bin/color_reference.dart`
with the lines of the new `color_scheme.dart` it names, and regenerate.
