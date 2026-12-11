# 0003. A Qt Quick Controls style on the templates, selected at run time, plus extra types

Status: accepted (2026-12-11), to be revisited when all controls an app needs are ported

## Context

Material 3 could come to Qt Quick as a set of types of its own (`M3Button`, ...) or as a
Qt Quick Controls style. A style lets an app keep writing `Button`, keeps the behavior,
accessibility and keyboard handling of Qt's templates, and works with everything that is
written against Qt Quick Controls.

A style does not cover everything: Material 3 has components and values without a
counterpart among Qt's controls (icons, state layers, elevation shadows, the token sets).

A style can name a fallback style in its `qmldir` (`import QtQuick.Controls.Basic auto`),
which is then used for every control the style does not have. Qt's documentation says the
fallback can be chosen at run time only if the style's `qmldir` does not choose one
(https://doc.qt.io/qt-6/qtquickcontrols-styles.html, "Run-Time Style Selection"). While
this project has few controls, apps need to choose: an app that looks like Material today
wants Qt's Material style for what is missing, and the project's own gallery and tests
want the missing controls to stay visible.

## Decision

- The project is a Qt Quick Controls style: each control is a QML file on the type of the
  same name in `QtQuick.Templates`.
- Style and extra types are one QML module, `Material3`.
- The extra types take their properties from the constructors of the original widgets, in
  name and meaning, so that the source can be read side by side with the port.
- Run-time style selection only: the app calls `QQuickStyle::setStyle("Material3")`
  before it loads QML.
- The module's `qmldir` names no fallback style. An app sets
  `QQuickStyle::setFallbackStyle("Material")` itself for controls that are not ported yet.
  The gallery and the tests of this repository set none: there a control that is not
  ported is Qt's Basic one, on purpose.
- The module is a static library with a static QML plugin, and one target links both.

## Consequences

- Controls from the fallback style take their colors from that style (Qt's `Material`
  attached type), not from `Theme`. An app sets both while it uses a fallback.
- With a static Qt, an app that uses the Material fallback imports
  `QtQuick.Controls.Material` somewhere in its QML, so that the plugin is linked.
- Compile-time style selection (`import Material3` instead of `import QtQuick.Controls`
  for the controls) is not supported for now.
- Verified with Qt 6.11.3: on macOS, and with a static Qt in the iOS Simulator, the
  statically linked style is found by its name.
- When every control an app needs is ported, the question of a fallback in the `qmldir`
  is asked again.
