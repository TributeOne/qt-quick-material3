# spring_reference

Writes what the original's spring simulation gives for a list of springs at a list of times.
The output is the reference that the port of it, `SpringSimulation` in
`src/material3/spring/`, is tested against: the tables in
`tests/auto/spring/tst_springsimulation.cpp`, which the test `spring/springsimulation` compares
number by number.

The program repeats nothing of the original. It calls the framework's `SpringSimulation`
(flutter: `physics/spring_simulation.dart`) with the twelve springs of the Material library's
class `Springs` (`generated/motion_defaults_m3e.g.dart`) and with springs of its own. The
framework's library `physics` needs the engine's `dart:ui`, so the program is a test file,
run by `flutter test`, and not a plain Dart program as `tools/color_reference` is.

| File | What |
|---|---|
| `test/spring_reference_test.dart` | The cases and the times; writes `build/spring_reference.txt` |
| `paste_reference.py` | Puts that file's tables between the marker lines of the test |
| `pubspec.yaml`, `pubspec.lock` | The package `material_ui` at the pinned version, on the pinned Flutter SDK |

## What it writes

Three tables, each as the rows of an array in C++, between marker lines
`spring_reference: <table> begin` and `spring_reference: <table> end`:

- `cases`: a name, the spring (mass, stiffness, damping coefficient), start, end, velocity at
  the start, `snapToEnd`, the kind of the spring as the original chose it (`SpringType`), and
  the first whole millisecond at which the original's simulation is done.
  - the twelve springs from 0 to 1 at rest;
  - springs with a velocity at the start, towards the end and away from it;
  - the other direction, and other ends than 0 and 1;
  - `snapToEnd`;
  - springs of another mass than 1, one of each kind;
  - springs made by `SpringDescription.withDampingRatio`;
  - every one of the twelve on its way from 0 to 1, given another end after 0.1 s (back to 0
    and on to 2): a new simulation from where the first one is, with the velocity it has.
- `samples`: for every case and each of 15 times from 0 to 2 s, the place `x`, the velocity
  `dx` and `isDone`.
- `discriminants`: for the twelve springs the number the original chooses the kind by,
  `damping * damping - 4 * mass * stiffness` in doubles.

Numbers are printed as Dart prints a double, the shortest text that reads back as the same
double, so the C++ compiler reads the original's values bit by bit.

`tests/auto/spring/tst_springcontroller.cpp` cites a few of these numbers too, each with the
name of its case.

## Regenerating the tables

Needs the Flutter SDK at the pinned version (`MATERIAL3_PIN_FLUTTER_VERSION` in
`cmake/SourcePin.cmake`); `pubspec.yaml` refuses another one. Below, `flutter` is its
executable.

```sh
cd tools/spring_reference
flutter pub get
flutter test
python3 paste_reference.py
```

`git diff` then shows what changed. With the same versions nothing does. After a change of a
pin, set the versions in `pubspec.yaml`, compare `SpringSimulation` in
`src/material3/spring/springsimulation.cpp` with the lines of the new
`physics/spring_simulation.dart` it names, and regenerate.

A number can differ in its last digits on another machine: the original computes with the
`pow`, `sin` and `cos` of the system's C library. The test allows for that and says by how
much; the tables in the repository were written on macOS on arm64.
