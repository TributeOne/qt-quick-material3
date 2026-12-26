# qt-quick-material3

Material 3 for Qt Quick: a Qt Quick Controls style, built on `QtQuick.Templates`, plus the
extra types Material 3 needs beyond Qt's controls. It is a port of the Material library of
Flutter, value by value, and is checked against images of the original.

<!-- screenshots: docs/images/... -->

## Why

- **Material 3.** Qt's own Material style is Material 2; this one is Material 3.
- **Ordinary Qt Quick Controls code keeps working.** An app selects the style and keeps
  writing `Switch`, `TextField`, `Dialog`; the components Qt has no control for are extra types
  named like the original's widgets.
- **Looks and motion come from the source, not from taste.** Every value is ported from
  the original at a pinned version and names its line there, and the result is compared
  with images of the original, with numbers.
- **Material 3 Expressive as a second level.** Material 3 is the default; a theme switches
  the second level on (`Theme.styleVariant`). It is built component by component: the
  buttons have their Expressive form and a number of components move by springs, others
  are open. See [Material 3 Expressive](docs/expressive.md).

## Quick start

Add the repository at a commit and link the one target:

```cmake
include(FetchContent)
FetchContent_Declare(material3
    GIT_REPOSITORY https://github.com/TributeOne/qt-quick-material3
    GIT_TAG <commit>
)
FetchContent_MakeAvailable(material3)

target_link_libraries(myapp PRIVATE Material3::Material3)
```

Select the style before the app loads its QML:

```cpp
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material3");
    // ...
}
```

Then write ordinary Qt Quick Controls. `import QtQuick.Controls` gives the controls and
`import Material3` the attached type `Theme`, the singletons and the extra types:

```qml
import QtQuick
import QtQuick.Controls
import Material3

ApplicationWindow {
    width: 400
    height: 720
    visible: true

    Theme.brightness: Theme.Dark
}
```

The theme, the safe area, the on-screen keyboard, text and the rest are in
[Using the style in an app](docs/using.md).

## Status

Early: the scaffold, the foundation and the first components. Nothing is stable and nothing
is packaged. The style works on macOS and, with a static Qt, in the iOS Simulator. What is
there, and which controls are still Qt's, is in
[Components and controls](docs/components.md); where the port differs from the original is
in [Known differences](docs/known-differences.md).

## Documentation

- [Using the style in an app](docs/using.md)
- [Components and controls](docs/components.md)
- [Material 3 Expressive](docs/expressive.md)
- [Known differences](docs/known-differences.md)
- [Building and testing](docs/building.md)
- [Decisions](docs/decisions/README.md): why things are the way they are
- [Contributing](CONTRIBUTING.md)

## License

BSD 3-Clause, see [LICENSE](LICENSE). The project is a port of Flutter's Material library
(BSD 3-Clause, Copyright 2013 The Flutter Authors); the ported files are marked in their
headers.

Parts that come from elsewhere, each described in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md):

- The color library that computes a color scheme from a seed color, a copy of Google's
  material-color-utilities in `third_party/material_color_utilities/`, under the Apache
  License 2.0 (its `LICENSE` file).
- The icon fonts: four font files of Google's Material Design icons, unchanged, in
  `src/material3/icons/`, under the Apache License 2.0
  (`src/material3/icons/MaterialDesignIcons_LICENSE.txt`).
- Constants and re-implemented calculations from Skia (BSD 3-Clause), in the shadow, in
  the stroke of an outline and in the layout of text lines.
- Two Roboto font files under `tools/golden/fonts/`, used only by the image comparison and
  not part of the library.

What an app that ships this project reproduces, in its documentation or its license
screen: `LICENSE`, `THIRD_PARTY_NOTICES.md` and the license texts that file points to
(`third_party/material_color_utilities/LICENSE`,
`src/material3/icons/MaterialDesignIcons_LICENSE.txt`).

Qt is not included; it is available under commercial and open-source licenses. Check
[Qt's licensing page](https://www.qt.io/licensing/).

This project is not affiliated with or endorsed by The Qt Company or Google. Qt is a
trademark of The Qt Company; Flutter and Material Design are trademarks of Google LLC.
Flutter's Material library is named here as what this project is ported from.
