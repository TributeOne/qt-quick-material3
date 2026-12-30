# third_party

Code of other projects that this project uses as it is. Each directory holds the upstream
files in the upstream layout, the upstream license, and nothing else but a build file.
`THIRD_PARTY_NOTICES.md` in the repository root lists them for apps that ship this project.

## material_color_utilities

Google's material-color-utilities, the C++ implementation: the HCT color space, tonal
palettes and dynamic color schemes. `ColorScheme::fromSeed` (`src/material3/color`) computes
a color scheme from a seed color with it
([decision 0006](../docs/decisions/0006-colors-and-color-utilities.md)).

- Origin and commit: `MATERIAL3_PIN_COLOR_UTILITIES_URL` and
  `MATERIAL3_PIN_COLOR_UTILITIES_COMMIT` in [`cmake/SourcePin.cmake`](../cmake/SourcePin.cmake).
- License: Apache License 2.0, `material_color_utilities/LICENSE` (upstream's file,
  unchanged).
- What was copied, from upstream's `cpp/` to `material_color_utilities/cpp/`: the
  directories `cam`, `contrast`, `dislike`, `dynamiccolor`, `palettes`, `scheme`,
  `temperature` and `utils`, without their tests (`*_test.cc`), and from `quantize` only
  `lab.h` and `lab.cc`, which `temperature` needs. Not copied: `blend`, `score`, the rest of
  `quantize`, and upstream's implementations in other languages. `score` and `quantize` would find
  the seed color of an image, but at the pinned commit they give other colors than the Dart
  package, so `src/material3/color` ports that from Dart
  ([decision 0039](../docs/decisions/0039-seed-color-of-an-image-ported-from-dart.md)).
- What was changed: one file, `cpp/utils/utils.cc`. `HexFromArgb()` used Abseil
  (`absl::StrCat(absl::Hex(argb))`); it uses `snprintf()` now, and the include of
  `absl/strings/str_cat.h` is gone, so that the copy needs no Abseil. The change is marked in
  the file. Every other file is byte for byte upstream's.
- `material_color_utilities/CMakeLists.txt` is this project's (upstream has no CMake files).
  It builds the sources as an object library that the module `Material3` takes into its own
  static library, with the compiler told not to fuse floating-point operations, so that
  the results are those of upstream's Dart implementation on every processor.

### Renewing the copy

The copy belongs to the pinned version of the source this project is ported from: that
version depends on one version of the Dart package `material_color_utilities`
(`MATERIAL3_PIN_COLOR_UTILITIES_DART_VERSION`), and the C++ commit has to compute the same
colors as that package.

1. Check out the new commit of upstream and replace the directories listed above with
   upstream's, again without `*_test.cc`. Check with
   `grep -rn '#include "' material_color_utilities/cpp` that no file includes a directory
   that is not there, and copy what is missing.
2. Redo the change to `cpp/utils/utils.cc` with its note, and check that no other use of
   Abseil came in: `grep -rn absl material_color_utilities/cpp` shows the note only.
3. Replace `material_color_utilities/LICENSE` with upstream's.
4. Write the new commit, and the new version of the Dart package if it changed, into
   `cmake/SourcePin.cmake`, and update this file and `THIRD_PARTY_NOTICES.md`.
5. Compare again: regenerate the reference data as
   [`tools/color_reference/README.md`](../tools/color_reference/README.md) says and run the
   test `color/colorscheme`, which compares every color of the reference with what the copy
   computes, and `color/imageseedcolor`, which does the same for the seed colors of images. When
   the version of the Dart package changed, compare `src/material3/color/colorquantizer.cpp` and
   `colorscore.cpp` with it first.
