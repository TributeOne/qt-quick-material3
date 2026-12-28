# shape_reference

Writes the shape that the original's label buttons of Material 3 Expressive show at moments
of its motion. The output is the reference that the port of that motion, `ButtonShapeMotion`
in `src/material3/buttons/`, is tested against: the tables in
`tests/auto/buttons/tst_buttonshapemotion.cpp`, which the test `buttons/buttonshapemotion`
replays on the port's buttons and compares number by number.

The program repeats nothing of the original. It builds the original's `FilledButton` (also
tonal), `TextButton`, `OutlinedButton` and `ElevatedButton` below a component theme of the variant
`StyleVariant.material3Expressive`, presses, releases and selects them, lets time pass with
the test clock, and after every step reads two shapes from the widgets:

- the shape of the button's `Material` as it is at that moment, the one its
  `_MaterialInterior` animates (`material.dart:870-927`), from the clipper of the
  `PhysicalShape` it builds;
- the shape the button's `InkWell` clips its ink to, its `customBorder`
  (`button_style_button.dart:596`), which is the shape of the state at once.

Each is asked to paint its interior on a canvas that only records the rounded rectangle it
is given, and the corner radius of that is what is written. Widgets need the engine's
`dart:ui`, so the program is a test file, run by `flutter test`, as `tools/spring_reference`
is.

| File | What |
|---|---|
| `test/shape_reference_test.dart` | The cases and their steps; writes `build/shape_reference.txt` |
| `paste_reference.py` | Puts that file's tables between the marker lines of the test |
| `pubspec.yaml`, `pubspec.lock` | The package `material_ui` at the pinned version, on the pinned Flutter SDK |

## What it writes

Two tables, each as the rows of an array in C++, between marker lines
`shape_reference: <table> begin` and `shape_reference: <table> end`:

- `cases`: a name, the kind of button, its size variant and shape variant, whether it is a
  toggle button (-1: none, 0: one that is not selected, 1: a selected one), the shorter side
  of its container and the corner radius at rest.
  - a press that is held, one that is released on the way, one that is pressed again on the
    way back, one that ends in the frame it began in, one that is released after the end;
  - the five sizes, round and square, pressed and released;
  - the toggle button: selected and deselected, round and square, deselected on the way,
    pressed while selected, pressed on the way to the selected shape (the corner of the way
    stays until the last moment and then steps to the pressed one; the port smooths that,
    [decision 0034](../../docs/decisions/0034-no-step-at-the-end-of-a-shape.md), and its test
    says so for the three cases it concerns), selected while pressed,
    and a tap that selects;
  - the text, the tonal, the outlined and the elevated button, and an outlined and an elevated
    toggle button.
- `steps`: for every case its steps in their order, each an event (`Press`, `Release`,
  `Select`, `Deselect`), after which one frame without time is drawn, or time that passes
  (`Wait`, in milliseconds), with the corner radius of the `Material` and that of the ink
  after the step.

Numbers are printed as Dart prints a double, the shortest text that reads back as the same
double, so the C++ compiler reads the original's values bit by bit.

## Regenerating the tables

Needs the Flutter SDK at the pinned version (`MATERIAL3_PIN_FLUTTER_VERSION` in
`cmake/SourcePin.cmake`); `pubspec.yaml` refuses another one. Below, `flutter` is its
executable.

```sh
cd tools/shape_reference
flutter pub get
flutter test
python3 paste_reference.py
```

`git diff` then shows what changed. With the same versions nothing does. After a change of a
pin, set the versions in `pubspec.yaml`, compare `ButtonShape::lerp` and
`ButtonShapeMotion` in `src/material3/buttons/buttonshapemotion.cpp` with the lines of the
framework's `painting/stadium_border.dart` and of `material.dart` they name, and regenerate.

The numbers do not depend on the machine: the original computes them with additions and
multiplications only, and the curve by halving an interval. The test compares them to
1e-9; the file that computes the port's is built without fused multiply-add for that
(`NO_FP_CONTRACT_SOURCES` in `src/material3/buttons/part.cmake`).
