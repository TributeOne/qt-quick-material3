# 0002. Name and terminology

Status: accepted (2026-12-11)

## Context

The project should read as a natural addition to Qt, use the words a Qt developer expects,
and not collide with names Qt already has. Two collisions are close: Qt's own Material
style has an attached type `Material`, and Qt Quick has a type `Easing`.

## Decision

- The repository is called `qt-quick-material3`.
- The QML module and the style are called `Material3`: `import Material3`,
  `QQuickStyle::setStyle("Material3")`, the CMake target `Material3::Material3`, the C++
  namespace `Material3`.
  - Not `QuickMaterial3`: the name is written in every QML file of an app, the shorter one
    reads better, it raises no question of a prefix, and Qt itself has no bare `Material`
    module to confuse it with; Qt's style is `QtQuick.Controls.Material`.
- The attached type is `Theme`, not `Material`. While controls are missing, an app may
  have Qt's Material style loaded as the fallback at the same time, and then both attached
  types are in use in one file. Two types named `Material` would need qualified imports
  everywhere.
- The singleton of the easing curves is `Easings`, not `Easing`: Qt Quick has `Easing`.
  The other token singletons are plural as well: `Durations`, `Shapes`, `Elevations`,
  `StateLayers`.
- No name of this project starts with `Qt` or `Q`; those belong to Qt.
- "Flutter" does not appear in a public name: no type, module, target, option or file of
  shipped code. Names say what a thing is, not where its code came from. Flutter is named
  in the documentation, in `THIRD_PARTY_NOTICES.md` and in the headers of ported files, as
  the origin.
- The pieces of the module's source are called **parts** (`src/material3/<part>/`), the
  example app the **gallery**.

## Consequences

- The README states that the project is not affiliated with The Qt Company or Google.
- The Qt and Material trademark guidelines are to be checked before the first release.
- A type of the original whose name collides with a Qt Quick type gets another name here,
  and that name is recorded where it is introduced.
