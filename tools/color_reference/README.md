# color_reference

Two programs that print what the source computes with colors, as reference data for the tests:
`color_reference.dart`, the schemes from seed colors, and `image_seed_reference.dart`, the seed
colors of images (below).

The first one prints the color schemes that the source's `ColorScheme.fromSeed` gives for a list
of seed colors. The output is the reference that `ColorScheme::fromSeed` of this project is tested
against: `tests/auto/color/data/seed_schemes.csv`, read by the test `color/colorscheme`
(`tests/auto/color/tst_colorscheme.cpp`), which compares every value exactly.

The source's `ColorScheme` needs the Flutter framework to run. Its `fromSeed` does two
things on top of the Dart package `material_color_utilities`: it picks the scheme class for
the variant and it maps the package's dynamic colors to its roles. This program repeats
those two places (`bin/color_reference.dart` names the lines) on the package alone, so it
runs with plain Dart. The package is pinned in `pubspec.yaml` and `pubspec.lock` to the
version the source depends on (`MATERIAL3_PIN_COLOR_UTILITIES_DART_VERSION` in
`cmake/SourcePin.cmake`).

## The schemes from seed colors

CSV with one header line, then one line per scheme: 7 seed colors (the baseline primary
`FF6750A4`, a blue, a red, a green, black, white, a brown), light and dark, the contrast
levels 0.0, 0.5, 1.0 and -1.0, and the nine variants of `DynamicSchemeVariant`: 504 lines.
The columns are `seed`, `brightness`, `contrastLevel`, `variant` and then every role
`ColorScheme.fromSeed` fills, in the order of the source, as `AARRGGBB`. The last three
roles (`background`, `onBackground`, `surfaceVariant`) are deprecated in the source and not
part of this project's `ColorScheme`; the test skips exactly these.

## The seed colors of images

`image_seed_reference.dart` prints what `ColorScheme.fromImageProvider` finds in 36 generated
images on the way to its seed color. The output is `tests/auto/color/data/image_seeds.csv`, read
by the test `color/imageseedcolor` (`tests/auto/color/tst_imageseedcolor.cpp`), which makes the
same images and compares every step exactly.

The images are 17 patterns in several sizes, below and above the 112 pixels to which the source
scales an image and not only square: gradients, flat colors (one, two, eight, a hundred), noise,
greys, a spot of color in grey, areas with noise as a photograph has them, and images that are not
opaque. They are made of whole numbers by functions in the program, the noise by a generator
there. Where a pattern has fewer colors than asked for, the package takes more from the image
with random numbers of a fixed seed; several patterns are there for that.

The columns are `pattern`, `width`, `height`, the size it is scaled to, `startingClusters` (the
colors of the first quantizer as it finds them, with red and blue in each other's place, as the
source hands them over), `colors` (`AARRGGBB:pixels`, in the order of the source's Map) and
`seed`. `FF4285F4` is the source's fallback, for an image without a color that suits.

The scaling needs the Flutter engine in the source, so the program repeats it (`scaled()`): the
pixel of the image that lies at the center of the scaled one, as Flutter's software renderer
computes it. Compared with that renderer in 1609 sizes, without a difference. Where a center is
between two pixels, Flutter's renderers for graphics cards take the one or the other.

With the argument `random` the program prints numbers of Dart's `Random` instead, for the seed the
package uses: `tests/auto/color/data/dart_random.csv`.

## Regenerating the data

Needs Dart 3.5 or later on the `PATH`. The data in the repository was generated with the
Dart that the pinned version of the Flutter framework brings (`MATERIAL3_PIN_FLUTTER_VERSION`
in `cmake/SourcePin.cmake`).

```sh
cd tools/color_reference
dart pub get
dart run bin/color_reference.dart > ../../tests/auto/color/data/seed_schemes.csv
dart run bin/image_seed_reference.dart > ../../tests/auto/color/data/image_seeds.csv
dart run bin/image_seed_reference.dart random > ../../tests/auto/color/data/dart_random.csv
```

`git diff` then shows what changed. With the same package version nothing does, whatever
the version of Dart. After a change of the pinned source, set the package version in
`pubspec.yaml` to the one the new source depends on, compare the programs in `bin`
with the lines of the new `color_scheme.dart` they name, and regenerate.
