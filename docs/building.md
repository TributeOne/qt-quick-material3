# Building and testing

How to build the module, the tests and the gallery, the CMake options, the checks against the
source, and where things are in the repository.

## Build and test

Requirements: Qt 6.9 or later with Qt Quick Controls, Qt Quick Shapes, Qt Quick Layouts and
Qt Shader Tools, CMake 3.21 or later, Ninja; for iOS, Xcode. Tested with Qt 6.11.3 only, on
macOS and in the iOS Simulator; 6.9, which brought `SafeArea`, is the minimum the build
declares and is not tested. The paths below assume Qt in `~/Qt/6.11.3`.

### macOS

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-macos
ctest --test-dir build-macos --output-on-failure
cmake --build build-macos --target all_qmllint     # qmllint over the module, the gallery and the tests

open build-macos/examples/gallery/Material3Gallery.app
```

The gallery lists one page per subject and has three controls for the whole window: the
brightness, the platform and "Material 3 Expressive", which switches that level on for
every page and for what a page opens (`Theme.styleVariant`; off at the start). It uses this style without a fallback: what is not ported yet
shows up as Qt's Basic control. At its start it logs one line with the style in use.

### iOS Simulator

Qt 6.11's iOS kit has an x86_64 simulator slice only, so the gallery runs in a simulator
with an iOS 17 runtime (under Rosetta on Apple silicon):

```sh
~/Qt/6.11.3/ios/bin/qt-cmake -S . -B build-iossim -G Xcode \
  -DCMAKE_OSX_SYSROOT=iphonesimulator -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DQT_HOST_PATH=$HOME/Qt/6.11.3/macos
xcodebuild -project build-iossim/Material3.xcodeproj -scheme Material3Gallery \
  -configuration Debug -sdk iphonesimulator -arch x86_64 CODE_SIGNING_ALLOWED=NO build

xcrun simctl install booted build-iossim/examples/gallery/Debug-iphonesimulator/Material3Gallery.app
xcrun simctl launch --console-pty booted com.example.material3.gallery
```

For a device, configure with `-DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64`,
your own `-DMATERIAL3_DEVELOPMENT_TEAM=<team id>` and
`-DMATERIAL3_GALLERY_BUNDLE_ID=<com.yourdomain.gallery>`, and build without
`CODE_SIGNING_ALLOWED=NO`. The automated tests are not built for iOS.

On an iPhone with a 120 Hz display the gallery runs at up to 120 Hz, as the original's
apps do there: Qt's display link asks for no frame rate on its own, so the gallery asks
for it before its application object exists (`examples/gallery/ios/refreshrate.mm`), and
its Info.plist carries `CADisableMinimumFrameDurationOnPhone` (`examples/gallery/ios/Info.plist.in`).
The style itself sets no frame rate.

### The gallery with the original's scrolling

For a comparison with the counter gallery (`tools/gallery_reference`) on a phone, the
gallery can scroll its pages with the scroll physics of the original instead of Qt Quick's
`Flickable` ([decision 0020](decisions/0020-gallery-scrolling-as-a-build-setting.md)):
configure it with the source directory of the related project qt-native-extras, whose
`PlatformScroller` then scrolls every list of the gallery, popups included:

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DMATERIAL3_GALLERY_NATIVEEXTRAS=<directory of qt-native-extras>
```

The same option works for iOS. At its start the gallery then logs a line per page and popup
with the scrollers it gave it (`GalleryScrollers: 1 scroller on AppBarPage`). The page
stack is then the `PageNavigator` of that project, with the original's page transition and
back swipe ([decision 0021](decisions/0021-each-page-has-its-app-bar-and-the-page-stack-is-a-build-setting.md)). Only the
gallery links the other project; the style and its tests never do.

### CMake options

| Option | Default | Effect |
|---|---|---|
| `MATERIAL3_BUILD_TESTS` | on when built on its own | Build the tests in `tests/auto` (needs Qt Test and Qt Quick Test). Not when cross-compiling |
| `MATERIAL3_BUILD_EXAMPLES` | on when built on its own | Build the gallery in `examples/gallery` |
| `MATERIAL3_BUILD_COMPARE` | on when built on its own | Build the capture program of the image comparison in `tools/compare/capture`. Not when cross-compiling |
| `MATERIAL3_BUILD_PIPELINES` | on when built on its own | Build the program that lists the ways of drawing Metal has to build pipelines for, in `tools/pipelines`. macOS only |
| `MATERIAL3_SYMBOLS_ROUNDED` | on when built on its own | Bring the fonts of Material Symbols Rounded, which `Theme.iconSet: Theme.MaterialSymbolsRounded` draws with: 1.8 MB in every app that links the library |
| `MATERIAL3_SOURCE_DIR` | empty | An unpacked `material_ui` at the pinned version (the directory that holds its `pubspec.yaml`), for the tests that check values against the source. The build does not need it |
| `MATERIAL3_COMPOSE_SOURCE_DIR` | empty | The unpacked sources jar of Compose Material 3 at the pinned version (the directory that holds `commonMain/`), the origin of what Material 3 Expressive has that the original lacks. No test reads it yet: what comes from there is checked by the tests of the components against numbers |
| `MATERIAL3_DEVELOPMENT_TEAM` | empty | iOS: Apple Development team ID for signing the gallery |
| `MATERIAL3_GALLERY_BUNDLE_ID` | `com.example.material3.gallery` | Bundle identifier of the gallery |
| `MATERIAL3_GALLERY_NATIVEEXTRAS` | empty | The source directory of qt-native-extras: the gallery scrolls with its `PlatformScroller` (decision 0020) and moves its pages with its `PageNavigator` (decision 0021) |

### Checks against the source

Four tests compare what was ported with the source itself and need it on the machine:
the archive named in `cmake/SourcePin.cmake`, unpacked. Without `MATERIAL3_SOURCE_DIR`
CTest reports them as skipped.

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DMATERIAL3_SOURCE_DIR=<directory of the unpacked material_ui>
cmake --build build-macos
ctest --test-dir build-macos -R 'icons/table|icons/drawings|animatedicon/data|tokens/source' --output-on-failure
```

- `icons/table`: the table of icon names is what `tools/icons/gen_icons.py` writes from
  the source's `icons.dart` and the lists of the icon fonts.
- `animatedicon/data`: the data of the animated icons is what
  `tools/animated_icons/gen_animated_icons.py` writes from the source's.
- `icons/drawings`: every icon is measured against the original's drawing, and the result
  is what the lists in `tools/icons` say (`tools/icons/check_drawings.py`). Besides the
  source it needs the icon font of the Flutter SDK, which is not in this repository, named
  by the environment variable `MATERIAL3_SOURCE_ICON_FONT` when the test runs, and the
  Python package Pillow; without either it is skipped too. See
  [tools/icons/README.md](../tools/icons/README.md).
- `tokens/source`: the values of `Durations`, `Easings`, `Springs`, `Shapes`, `Elevations`
  and `StateLayers` are those on the cited lines of the source, every corner radius that the
  source's Expressive defaults write out is a value of `Shapes`, and the font size, the
  weight, the letter spacing and the height of the thirty styles of `Theme.textTheme` are
  those of the source's text theme of Material 3 Expressive, the fifteen also those of
  Material 3 (`tools/token_reference`).

## Repository layout

| Path | What |
|---|---|
| `src/material3` | The QML module `Material3`, made of parts: one directory each (`theme`, `controls`, ...) |
| `tests/auto` | The automated tests, one directory per part |
| `examples/gallery` | The gallery app: one page per subject in `pages/` |
| `tools` | Tools that compare this port with the original: reference data (`color_reference`, `token_reference`, `spring_reference`, `shape_reference`, `polygon_reference`, `icons`, `animated_icons`), reference images (`golden`), the image comparison (`compare`), the counter gallery built from the original (`gallery_reference`) and the comparison of motion with Compose Material 3, step by step (`compose_reference`); and the check that the table of Material 3 Expressive answers for every part (`expressive_coverage`) |
| `cmake/SourcePin.cmake` | The versions of the sources this project is ported from |
| `third_party` | Copies of other projects' code, each with its license: the color library |
| `docs/decisions` | Why things are the way they are |

How to add a part, a test or a gallery page is in [CONTRIBUTING.md](../CONTRIBUTING.md).
