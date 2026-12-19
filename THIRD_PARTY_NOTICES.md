# Third-party notices

This project is licensed under the BSD 3-Clause License (see `LICENSE`). The parts listed
here come from other projects and keep their own copyright. An app that ships this project
in binary form reproduces `LICENSE`, these notices and the two license texts they point
to: `third_party/material_color_utilities/LICENSE` and
`src/material3/icons/MaterialDesignIcons_LICENSE.txt`.

## Flutter (the Material library, `material_ui`)

This project is a port of the Material library of Flutter, the package `material_ui`
(https://github.com/flutter/packages/tree/main/packages/material_ui), with values that
live below it taken from the Flutter framework (https://github.com/flutter/flutter). The
versions are written down in `cmake/SourcePin.cmake`. Its defaults, measures, colors and
behavior are re-implemented in C++ and QML. The following files are derived from it and
carry a header saying so:

- `src/material3/theme/theme.h`, `src/material3/theme/theme.cpp`
- `src/material3/controls/ApplicationWindow.qml`, `src/material3/controls/Page.qml`
- `src/material3/motion/durations.h`, `src/material3/motion/easings.h`,
  `src/material3/motion/easings.cpp`
- `src/material3/motion/animationcontroller.h`, `src/material3/motion/animationcontroller.cpp`,
  `src/material3/gesture/dragfilter.h`, `src/material3/gesture/dragfilter.cpp` (from the
  framework), `src/material3/color/colormath.h`, `src/material3/color/colormath.cpp` (from
  its engine)
- `src/material3/shape/shapes.h`, `src/material3/elevation/elevations.h`,
  `src/material3/state/statelayers.h`
- `src/material3/icons/icondata.h`, `src/material3/icons/icondata.cpp`,
  `src/material3/icons/icontable.cpp` (generated from its `icons.dart`),
  `src/material3/icons/Icon.qml`
- `src/material3/color/colorscheme.h`, `src/material3/color/colorscheme.cpp`,
  `src/material3/color/elevationoverlay.h`, `src/material3/color/elevationoverlay.cpp`,
  `tools/color_reference/bin/color_reference.dart`
- `src/material3/typography/textstyle.h`, `src/material3/typography/textstyle.cpp`,
  `src/material3/typography/texttheme.h`, `src/material3/typography/texttheme_p.h`,
  `src/material3/typography/texttheme.cpp`, `src/material3/typography/typography.h`,
  `src/material3/typography/typography.cpp`
- `src/material3/density/visualdensity.h`
- `src/material3/controls/Label.qml`
- `src/material3/ink/inkripple.h`, `src/material3/ink/inkripple.cpp`,
  `src/material3/ink/inkfeatures.h`, `src/material3/ink/inkfeatures.cpp`,
  `src/material3/ink/StateLayer.qml`, `src/material3/ink/ControlInk.qml`
- `src/material3/switch/switchmotion.h`, `src/material3/switch/switchmotion.cpp`,
  `src/material3/switch/switchinput.h`, `src/material3/switch/switchinput.cpp`,
  `src/material3/switch/Switch.qml`, `src/material3/switch/SwitchIndicator.qml`
- `src/material3/toggle/togglemotion.h`, `src/material3/toggle/togglemotion.cpp` (with the
  framework)
- `src/material3/listtile/listtilelabel_p.h`, `src/material3/listtile/listtilelabel.cpp`
- `src/material3/listtile/listtiletexts.h`, `src/material3/listtile/listtiletexts.cpp` (with the
  framework)
- `src/material3/radio/radiolook.h`, `src/material3/radio/radiolook.cpp`,
  `src/material3/radio/RadioButton.qml`, `src/material3/radio/RadioIndicator.qml`,
  `src/material3/radio/radiochoice.h`, `src/material3/radio/radiochoice.cpp` (the last two from
  the framework)
- `src/material3/slider/slidermotion.h`, `src/material3/slider/slidermotion.cpp`,
  `src/material3/slider/sliderinput.h`, `src/material3/slider/sliderinput.cpp`,
  `src/material3/slider/Slider.qml`, `src/material3/slider/SliderThumb.qml`,
  `src/material3/slider/SliderTrack.qml`, `src/material3/slider/SliderValueIndicator.qml`
- `src/material3/bottomappbar/BottomAppBar.qml`
- `src/material3/navigationbar/NavigationBar.qml`,
  `src/material3/navigationbar/NavigationDestination.qml`,
  `src/material3/navigationbar/navigationmotion.h`,
  `src/material3/navigationbar/navigationmotion.cpp` (with the framework)
- `src/material3/buttons/FloatingActionButton.qml`
- `src/material3/card/Card.qml`
- `src/material3/dialog/SimpleDialog.qml`, `src/material3/dialog/SimpleDialogOption.qml`
- `src/material3/dialog/simpledialogrows.h`, `src/material3/dialog/simpledialogrows.cpp` (from
  the framework)
- `src/material3/snackbar/SnackBarMessenger.qml`
- `src/material3/materialbanner/MaterialBanner.qml`
- `src/material3/wrap/overflowrow.h`, `src/material3/wrap/overflowrow.cpp` (from the framework)
- `src/material3/wrap/Wrap.qml`, `src/material3/wrap/wraplayout.h`,
  `src/material3/wrap/wraplayout.cpp` (from the framework)
- `src/material3/expansiontile/ExpansionTile.qml`,
  `src/material3/expansiontile/expansionframe.h`,
  `src/material3/expansiontile/expansionframe.cpp` (with the framework)
- `src/material3/textfield/SelectableText.qml`
- `src/material3/searchbar/SearchBar.qml` (with the framework)
- `src/material3/textfield/MultilineTextField.qml` (with the framework),
  `src/material3/textfield/TextFieldContainer.qml`
- `src/material3/textfield/TextSelectionHandles.qml`,
  `src/material3/textfield/TextSelectionHandle.qml`,
  `src/material3/textfield/TextSelectionToolbar.qml`,
  `src/material3/textfield/DesktopTextSelectionToolbar.qml` (with the framework),
  `src/material3/textfield/TextSelectionToolbarButton.qml`
- `src/material3/textfield/clipboardstatus.h`, `src/material3/textfield/clipboardstatus.cpp`
  (from the framework)
- `src/material3/textfield/TextMagnifier.qml`, `src/material3/textfield/magnifier.frag` (with
  the framework and its engine)
- `src/material3/textfield/mouseselection.h`, `src/material3/textfield/mouseselection.cpp` (from
  the framework)
- `src/material3/textfield/longpressdrag.h`, `src/material3/textfield/longpressdrag.cpp` (from
  the framework)
- `src/material3/tabs/tabmotion.h`, `src/material3/tabs/tabmotion.cpp`,
  `src/material3/tabs/tabstrip.h`, `src/material3/tabs/tabstrip.cpp`,
  `src/material3/tabs/TabBar.qml`, `src/material3/tabs/TabButton.qml`,
  `src/material3/tabs/tabpages.h`, `src/material3/tabs/tabpages.cpp`,
  `src/material3/tabs/TabBarView.qml`
- `src/material3/refreshindicator/refreshcircle.h`,
  `src/material3/refreshindicator/refreshcircle.cpp`,
  `src/material3/refreshindicator/refreshpull.h`,
  `src/material3/refreshindicator/refreshpull.cpp`,
  `src/material3/refreshindicator/RefreshIndicator.qml`,
  `src/material3/refreshindicator/RefreshProgressIndicator.qml`
- `src/material3/shadow/physicalshadow.h`, `src/material3/shadow/physicalshadow.cpp`,
  `src/material3/shadow/ElevationShadow.qml` (with numbers of the framework's engine, which
  is part of the Flutter repository)
- `src/material3/viewinsets/viewinsets.h`, `src/material3/viewinsets/viewinsets.cpp` (from
  the framework and its engine)
- `src/material3/reveal/reveal.h`, `src/material3/reveal/reveal.cpp`,
  `src/material3/reveal/caretreveal.h`, `src/material3/reveal/caretreveal.cpp`,
  `src/material3/reveal/flickablescroll_p.h`, `src/material3/reveal/flickablescroll.cpp`
  (from the framework)

- `src/material3/scrollbar/scrollbargeometry.h`,
  `src/material3/scrollbar/scrollbargeometry.cpp`, `src/material3/scrollbar/scrollbarlook.h`,
  `src/material3/scrollbar/scrollbarlook.cpp`, `src/material3/scrollbar/scrollbarinput.h`,
  `src/material3/scrollbar/scrollbarinput.cpp`, `src/material3/scrollbar/ScrollBar.qml`,
  `src/material3/scrollbar/ScrollIndicator.qml`
  (from the framework, with numbers of `material_ui` and of `cupertino_ui`, see below)

`material_ui` is distributed under the following license. The Flutter framework is
distributed under the same terms, with the copyright line "Copyright 2014 The Flutter
Authors. All rights reserved."

```
Copyright 2013 The Flutter Authors

Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above
      copyright notice, this list of conditions and the following
      disclaimer in the documentation and/or other materials provided
      with the distribution.
    * Neither the name of Google Inc. nor the names of its
      contributors may be used to endorse or promote products derived
      from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Flutter (the Cupertino library, `cupertino_ui`)

The scroll bar on iOS has the measures, the colors and the times of the
`CupertinoScrollbar` of the package `cupertino_ui`
(https://github.com/flutter/packages/tree/main/packages/cupertino_ui), which the Material
library shows there. The version is written down in `cmake/SourcePin.cmake`. The files derived
from it are those of `src/material3/scrollbar/` listed above, and on iOS the selection's parts
(decision 0024): `src/material3/textfield/CupertinoTextMagnifier.qml`,
`src/material3/textfield/CupertinoTextSelectionToolbar.qml`,
`src/material3/textfield/CupertinoTextSelectionToolbarButton.qml`,
`src/material3/textfield/cupertinoshape.frag`, on macOS
`src/material3/textfield/CupertinoDesktopTextSelectionToolbar.qml` and
`src/material3/textfield/CupertinoDesktopTextSelectionToolbarButton.qml`, and the handle of iOS in
`src/material3/textfield/TextSelectionHandle.qml` and its choice in
`src/material3/textfield/TextSelectionHandles.qml`. Its license, read in the `LICENSE` of
version 1.1.8, is BSD-3-Clause. The package is distributed under
the license of `material_ui` above, word for word, with the same copyright line, "Copyright
2013 The Flutter Authors".

## Material Design icons (the icon fonts)

The icons are drawn with four font files of Material Design icons
(https://github.com/google/material-design-icons), one per style: regular, outlined, round
and sharp. What is known about the files:

- They come from that repository at commit `10ecc14790612ca8fd164e3f4ffe9c16fc50d5b7`,
  from its directory `font/`, and are unchanged:
  - `src/material3/icons/MaterialIcons-Regular.ttf`
  - `src/material3/icons/MaterialIconsOutlined-Regular.otf`
  - `src/material3/icons/MaterialIconsRound-Regular.otf`
  - `src/material3/icons/MaterialIconsSharp-Regular.otf`
  - the list of the glyph names and code points of each font, from the same directory:
    `src/material3/icons/MaterialIcons-Regular.codepoints`,
    `MaterialIconsOutlined-Regular.codepoints`, `MaterialIconsRound-Regular.codepoints` and
    `MaterialIconsSharp-Regular.codepoints`
- The commit and the SHA-256 checksum of every file are written down in
  `cmake/SourcePin.cmake`, and the build stops when a file is another one.
- The repository states the Apache License 2.0 for the icons published there (its files
  `LICENSE` and `README.md`, section "License", at that commit). Its file `LICENSE`, the
  text of the Apache License, Version 2.0, is reproduced unchanged in
  `src/material3/icons/MaterialDesignIcons_LICENSE.txt`.
- The copyright entries of the fonts' own name tables read "Copyright 2018 Google, Inc. All
  Rights Reserved." (the regular font) and "Copyright 2019 Google LLC. All Rights
  Reserved." (the other three).

Derived from the lists: the code points in `src/material3/icons/icontable.cpp`, the
generated table of icon names. The names in that table are Flutter's (see above).

The fonts are compiled into the library as resources; an app that ships this project
reproduces `src/material3/icons/MaterialDesignIcons_LICENSE.txt` with these notices.

## material-color-utilities (the color library)

`third_party/material_color_utilities/` is a copy of the C++ implementation of Google's
material-color-utilities (https://github.com/material-foundation/material-color-utilities),
Copyright 2022 and 2023 Google LLC, at the commit written down in `cmake/SourcePin.cmake`. It
computes a color scheme from a seed color and is compiled into the library.

It is distributed under the Apache License, Version 2.0. The license text is upstream's
file, unchanged, in `third_party/material_color_utilities/LICENSE`; an app that ships this
project reproduces that file with these notices.

The copy holds a part of upstream's `cpp/` directory, without the tests. One file was
changed: `cpp/utils/utils.cc` no longer uses the Abseil library (`HexFromArgb()` uses
`snprintf()` instead of `absl::StrCat`), and says so at the place of the change. The other
copied files are unchanged. `third_party/material_color_utilities/CMakeLists.txt` is not
upstream's but part of this project. `third_party/README.md` lists what was copied.

## Skia (the shadow of an elevated surface, the stroke of an outline, text lines)

No file of Skia is copied. Constants and calculations are re-implemented, with the file
and line of each in the code.

The Flutter engine draws the shadow of an elevated surface with Skia
(https://skia.googlesource.com/skia), at the revision written down in
`cmake/SourcePin.cmake` (`MATERIAL3_PIN_SKIA_REVISION`). The formulas of that shadow for a directional light (the
geometry of the ambient and the spot shadow, the tonal color, the polynomial of the soft
edge) are re-implemented in `src/material3/shadow/physicalshadow.h`,
`src/material3/shadow/physicalshadow.cpp` and `src/material3/shadow/elevationshadow.frag`,
which carry a header saying so. The files they are taken from are Copyright 2017 and
2018 Google LLC. Skia is distributed under the following license:

```
Copyright (c) 2011 Google Inc. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are
met:

  * Redistributions of source code must retain the above copyright
    notice, this list of conditions and the following disclaimer.

  * Redistributions in binary form must reproduce the above copyright
    notice, this list of conditions and the following disclaimer in
    the documentation and/or other materials provided with the
    distribution.

  * Neither the name of the copyright holder nor the names of its
    contributors may be used to endorse or promote products derived
    from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The same revision of Skia strokes the outline of the original's outlined buttons and
text fields. How its stroker puts quadratic pieces along the offset curves of a rounded
corner and how its scan converter covers them with chords (`src/core/SkStroke.cpp`,
`src/core/SkAnalyticEdge.cpp` and `SkAnalyticEdge.h`, `src/core/SkDraw.cpp`, Copyright
2006 and 2008 The Android Open Source Project) is re-implemented in
`src/material3/outline/outlinecoverage.h`, `src/material3/outline/outlinecoverage.cpp`
and `src/material3/outline/outline.frag`, which carry a header saying so.

The same revision of Skia lays out the text of the original. Its rules for the height of
a line and the place of the glyphs in it (`modules/skparagraph/src/Run.h` and `Run.cpp`,
Copyright 2019 Google LLC) are re-implemented in `src/material3/typography/textleading.h`
and `src/material3/typography/textleading.cpp`, which carry a header saying so.

## Roboto (fonts of the image comparison, not part of the library)

`tools/golden/fonts/Roboto-Regular.ttf` and `tools/golden/fonts/Roboto-Medium.ttf` are the
unchanged files of the Flutter SDK 3.47.9, from its `material_fonts` artifact. The license
text that the SDK ships beside them, `Roboto_LICENSE.txt`, is the text of the Apache
License, Version 2.0, and lies unchanged beside them as
`tools/golden/fonts/Roboto_LICENSE.txt`. The copyright entry of the fonts' name tables
reads "Copyright 2011 Google Inc. All Rights Reserved.", their license entry "Licensed
under the Apache License, Version 2.0".

The two files are used only by the image comparison: the reference images are set in them
(`tools/golden/README.md`, "Font"). They are not compiled into the library, and the
library ships no text font.

## Qt

This project builds against Qt 6 (https://www.qt.io), which is not included in this
repository. Qt is available under commercial licenses and under open-source licenses
(LGPLv3, GPLv2/GPLv3 depending on the module); see https://www.qt.io/licensing/ and the
license files of your Qt installation.
