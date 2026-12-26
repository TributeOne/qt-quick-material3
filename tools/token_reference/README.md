# token_reference

Checks the token singletons of the module (`Durations`, `Easings`, `Springs`, `Shapes`,
`Elevations`, `StateLayers`) and the geometry of the text theme against the source they are
ported from. Python 3, standard
library only. The source is an unpacked `material_ui` at the version in
`cmake/SourcePin.cmake`; below, `<source>` is the directory that holds its `pubspec.yaml`.

| File | What |
|---|---|
| `check_tokens.py` | Compares what the library exposes with the source |
| `dump_tokens.cpp` | The program `Material3TokenDump`: prints the six singletons and the styles of the text theme as JSON, read through their properties. Built with the tests |
| `cubic_reference.py` | Prints the expected values of the curve test |
| `CMakeLists.txt` | Builds the program and adds the CTest entry `tokens/source`; included by `tests/auto` |

## The check

It runs with the tests when the build knows the source, and is reported as skipped when
it does not:

```sh
cmake -S . -B build-macos -DMATERIAL3_SOURCE_DIR=<source>
cmake --build build-macos
ctest --test-dir build-macos -R tokens/source --output-on-failure
```

By hand:

```sh
python3 tools/token_reference/check_tokens.py \
    --dump build-macos/tests/auto/token_reference/Material3TokenDump --source <source>
```

- `Durations` and `Easings`: every constant of the source's classes `Durations` and
  `Easing` in `lib/src/generated/motion_defaults_m3.g.dart` is read from that file and
  compared by name and value, in both directions. A curve here is the list a QML
  animation takes, the source's four numbers followed by the end point 1, 1.
- `Springs`: every constant of the source's class `Springs` in
  `lib/src/generated/motion_defaults_m3e.g.dart` is read from that file and compared by name
  and by its mass, stiffness and damping, in both directions. The damping is the damping
  coefficient in the source and here, not the damping ratio of the Material token.
- `Shapes`, `Elevations`, `StateLayers`: the source has no class for them, it writes
  the numbers out in each component's defaults. Every value has one line of the source in
  the table `CITATIONS` of the script; the number on that line is compared. A value
  without an entry there is reported, so a new value needs its line. In the other direction,
  every corner radius that the defaults of Material 3 Expressive write out
  (`lib/src/generated/*_m3e.g.dart`) has to be a value of `Shapes`: the source has no corner
  size of that level which the scale of Material 3 lacks, and one that a later version
  brings is reported with its line.
- The text theme: the font size, the weight, the letter spacing and the height of every
  style of the source's `_M3ETypography.englishLike` in
  `lib/src/generated/typography_defaults_m3e.g.dart`, the fifteen styles and their fifteen
  emphasized variants, are compared by name and value with the styles of
  `Theme.textTheme`, in both directions; and the fifteen of `_M3Typography.englishLike` in
  `lib/src/generated/typography_defaults_m3.g.dart` as well, which have the same numbers.
- The script refuses a source whose version is not the pinned one.

Exit codes: 0 equal, 1 differences (one per line), 77 no source given (skipped), 2 wrong
usage or a wrong source.

## The values of the curve test

`tests/auto/motion/tst_easings.cpp` compares `Cubic::transform` with values of the
source's algorithm (the bisection of the framework's `Cubic.transform`). The values in
the test come from `cubic_reference.py`, a second implementation of that algorithm that
shares no code with the C++ one. To make them again, for example after the pin moved:

```sh
(cd tools/token_reference && python3 cubic_reference.py <source>)
```

and paste the output between the lines `cubic_reference.py: begin` and
`cubic_reference.py: end` of the test.
