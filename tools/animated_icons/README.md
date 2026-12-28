# animated_icons

The data of the animated icons, `src/material3/animatedicon/animatedicondata.cpp`, is written
from the source's own generated files (`lib/src/animated_icons/data/<icon>.g.dart` of the
package `material_ui`) and never edited by hand. The numbers are copied as they are written
there, so both sides read the same doubles.

| File | What |
|---|---|
| `gen_animated_icons.py` | Writes the data; `--check` fails when the file is not what a run gives |
| `reference/` | Runs the original's `AnimatedIcon` and writes down what it draws |

```sh
tools/animated_icons/gen_animated_icons.py <material_ui>            # writes the data
tools/animated_icons/gen_animated_icons.py --check <material_ui>    # the CTest entry animatedicon/data
```

`<material_ui>` is the directory of the unpacked package at the version in
`cmake/SourcePin.cmake`. Python 3.10 or later, the standard library only. The script stops at
anything in a source file that it does not know.

Only the icons an app has needed are there. Another one is its name in `ICONS` of the script and
in the enumeration of `src/material3/animatedicon/animatedicons.h`, in the same order.

## The reference

`reference/test/animated_icon_reference_test.dart` builds the original's widget at eleven values
of its progress, gives its painter a canvas that records, and lets the commands of its paths
write into a path that records: every number is computed by the original's code from the
original's data. The table stands in `tests/auto/animatedicon/tst_animatediconframe.cpp`, which
compares the port with it bit by bit. Dart prints a double as the shortest text that reads back
as the same double.

It needs the Flutter SDK at the pinned version (`MATERIAL3_PIN_FLUTTER_VERSION`); below,
`flutter` is its executable.

```sh
cd tools/animated_icons/reference
flutter pub get
flutter test
python3 paste_reference.py
```

With the same versions `git diff` shows nothing after that.
