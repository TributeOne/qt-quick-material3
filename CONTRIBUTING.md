# Contributing

These conventions keep the repo predictable. They follow Qt's own practice wherever Qt has
one: the [Qt Coding Style](https://wiki.qt.io/Qt_Coding_Style), the
[Qt Coding Conventions](https://wiki.qt.io/Coding_Conventions) and the
[QML Coding Conventions](https://doc.qt.io/qt-6/qml-codingconventions.html). When this file
is silent, do what Qt does.

## Language

Everything in the repo is English: code, identifiers, comments, documentation, commit
messages, issues and pull requests.

## Scope

- A component (a control, a token set, an extra type) enters the repo when a real app
  needs it. Nothing in advance; the exceptions are written down in
  [decision 0025](docs/decisions/0025-parts-the-source-lacks.md),
  [decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md) and
  [decision 0035](docs/decisions/0035-the-rest-of-the-component-library.md).
- Material 3, and Material 3 Expressive as a second level of every component, which
  `Theme.styleVariant` switches on. The default is Material 3, and with it a component is
  what it is without the second level. An Expressive part comes from the source where the
  source has it, otherwise from Material's library for Jetpack Compose, with its origin named
  as decision 0025 names one, and moves to the source once the pin brings it; a third-party
  package is no origin. All of Expressive is in scope
  ([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)).
- A port, not a design: looks and behavior come from the source at the pinned version
  ([decision 0001](docs/decisions/0001-port-from-flutter-pinned.md)), not from the
  Material specification and not from taste. A component of Material 3 that the source does
  not have comes from Material's Android library or, where that has none either, from the
  specification's own numbers, with its origin named, its own way of writing references
  and tests against the origin's values in the place of the image comparison and the
  counter gallery ([decision 0025](docs/decisions/0025-parts-the-source-lacks.md)).
- A widget of the framework's widgets library enters only when a Material part of the source
  needs it for a component of Material 3, and is then ported as the Material library is,
  under the widget's name
  ([decision 0031](docs/decisions/0031-parts-of-the-widgets-library.md)).
- No imitation of a platform's own look. `Theme.platform` selects what the source itself
  does differently per platform, nothing more.

## Repository layout

```
src/material3/           the QML module Material3
src/material3/<part>/    one directory per part, lowercase, one word, with its part.cmake
tests/auto/<part>/       the automated tests of a part
tests/shared/            what the test programs and the tools share: the clipboard's guard
examples/gallery/        the gallery app
examples/gallery/pages/  its pages, one file per page
tools/                   tools that compare the port with the original
cmake/                   CMake files included by the build; SourcePin.cmake
third_party/             copies of other projects' code, each with its license
docs/                    documentation
docs/decisions/          decision records: what was decided and why
```

New top-level directories need a reason that none of the above covers.

`README.md` is the front page and stays short; reference text goes to `docs/`: the
components to `docs/components.md`, the known differences to `docs/known-differences.md`,
the table of Material 3 Expressive to `docs/expressive.md`, the build instructions to
`docs/building.md` and how an app uses the style to `docs/using.md`.

## Naming

| Thing | Rule | Example |
|---|---|---|
| QML module URI, style name | `Material3` | `import Material3`, `QQuickStyle::setStyle("Material3")` |
| CMake target to link | `Material3::Material3` | |
| CMake option, cache variable | prefix `MATERIAL3_` | `MATERIAL3_BUILD_TESTS` |
| Part directory | lowercase, one word | `src/material3/theme` |
| C++ file | lowercase class name, no separators | `theme.h`, `theme.cpp` |
| Private header | suffix `_p.h` | `theme_p.h` |
| QML file | PascalCase; a control is named like the type in `QtQuick.Templates` it is built on | `ApplicationWindow.qml` |
| C++ test | `tst_<name>.cpp`, lowercase | `tests/auto/theme/tst_theme.cpp` |
| Qt Quick test | `tst_<name>.qml`, lowercase | `tests/auto/theme/tst_theme.qml` |
| Gallery page | `<Name>Page.qml` | `examples/gallery/pages/ThemePage.qml` |
| Python tool | `snake_case.py` | |
| Shell script | lowercase with hyphens | |
| Documentation | lowercase with hyphens | `docs/decisions/0002-name-and-terminology.md` |

- Public C++ classes live in the namespace `Material3`. The prefixes `Q` and `Qt` are
  reserved for Qt and are not used.
- "Flutter" does not appear in a public name: no type, module, target, option or file of
  shipped code carries it. It is named in documentation, in `THIRD_PARTY_NOTICES.md` and in
  the headers of ported files, as what the code is ported from.
- The attached type is `Theme`, never `Material`; the easing singleton is `Easings`, never
  `Easing` ([decision 0002](docs/decisions/0002-name-and-terminology.md)).
- File names are unique in the whole module, across parts: every QML file of the module
  ends up in one directory, and a header is included by its bare name by generated code.
  The build stops when two parts bring the same name.
- Classes and QML types are `PascalCase`, functions, properties and variables `camelCase`,
  members `m_camelCase`.
- Properties of an extra type follow the constructor arguments of the original widget, in
  name and meaning ([decision 0003](docs/decisions/0003-controls-style-on-templates.md)).
- Property change signals are named `<property>Changed`. Other signals describe what
  happened or what is asked for.

## C++

- Qt Coding Style: 4 spaces, no tabs, at most 100 columns, `Type *name`, braces on their
  own line for functions and classes and attached for control statements.
- Formatted by hand; no formatter is run over the C++ code. Format the lines you touch;
  do not reformat a whole file in a change that does something else.
- `#pragma once` in headers. Include order: own header, this repo, Qt, standard library.
- Qt types and containers in public interfaces. No exceptions and no RTTI.
- Types exposed to QML use `QML_ELEMENT` (or `QML_SINGLETON`). Properties that are not
  meant to be overridden are `FINAL`.
- Comments say why, not what. They state the constraint the code works around.

## QML

- The format is the output of `qmlformat`. Run it on every QML file you write or change.
- QML Coding Conventions, including the order inside an object: `id`, property
  declarations, signals, functions, property bindings, child objects, states, transitions.
- New QML passes `qmllint` without warnings. Use `required property` and typed properties
  instead of untyped lookups.
- In test files, write test functions as named functions (`function test_x() { ... }`).
- Traps found with Qt 6.11.3:
  - qmllint silently skips a whole file, with exit code 0 and no output, when an arrow
    function with a block body declares `const` or `let`. After adding a QML file, plant
    a wrong property once and see that qmllint reports it.
  - A local value or a parameter that an arrow function captures is not checked anywhere
    in its function, inside the arrow function or outside it, typed or not
    (`function waitFor(x: Text) { tryVerify(() => !x.wrongName) }` passes qmllint). A
    local value that no arrow function captures is checked, as are ids and the arrow
    function's own parameters. Let the arrow function only hand values on, to a member
    function that reads them (`tryVerify(() => testCase.lineCountAtLeast(label, 3))`).
  - qmllint does not check writes to a property that does not exist (`item.wrongName = 1`).
  - A function typed `: list<string>` turns an empty array into `[""]`, a list of one
    empty string, when its result is assigned to a `list<string>` property. Return `var`
    (`examples/gallery/pages/IconsPage.qml`).
  - `anchors.centerIn` puts an item of an odd width or height on a whole pixel. Where the
    half pixel matters, set `anchors.alignWhenCentered: false`.
  - A property named `style` declared on a `Text` or a `Label`, in a test for example,
    shadows `Text.style` without a warning at run time. Choose another name.
  - qmlcachegen compiles `condition ? { ... } : { ... }` with an object literal that is not
    empty in both branches wrongly, in a binding and in a function: where the condition is
    true the value is `undefined`, without a warning, and only in compiled code
    (`QML_DISABLE_DISK_CACHE=1` gives the right one). Write typed properties, or a `return`
    for each object (`if (condition) return { ... }; return { ... };`). After a build,
    `python3 tools/compiled_qml/check_compiled_qml.py build-macos` finds every compiled
    function that reads a value which not every way through it has set; the CTest entry
    `compiledqml/values` runs it, and `compiledqml/valuesselftest` checks that check. It knows
    the generated code of Qt 6.11 alone, and with another version that entry is skipped.
  - `=== null` and `?.` tell compiled code only whether there is a pointer. An object that Qt has
    marked as deleted is there for them until its destructor is through, and the next read throws
    "Cannot read property ... of null", while the interpreter reads the object itself as null. It
    is met where something that lives on, like an entry from a `Repeater`, still points to the
    container that goes and is told of a change meanwhile: its parent, its index. Ask C++ there,
    as `MenuItem` does with `MenuPanel.isAlive()`. The rows of
    `tests/auto/motion/tst_goneontheway.cpp` need children from a `Repeater` to show it.

## Controls

A control of the style is ported from its defaults in the source. The rules that hold for
every one:

- One file on the type of the same name in `QtQuick.Templates`
  (`import QtQuick.Templates as T`, `T.Button { ... }`). It reads what it needs from
  `Theme` and the token singletons.
- A component that has no counterpart of the same name among the templates is an extra
  type named like the original's widget, on the template that gives it its behavior
  ([decision 0015](docs/decisions/0015-extra-types-named-after-the-original.md)). The
  rules below hold for it too.
- The parts the image comparison measures are reachable as items: `background` is the
  container, assigned directly and not wrapped in an anonymous intermediate item; the
  control itself is the tap target; every other part is a read-only property
  `<part>Item` of the type `Item`, named after the part in the reference (`labelItem`,
  `iconItem`, `titleItem`), null while the part does not exist. `contentItem` is not a
  part: a control stretches it over the whole area inside its paddings. Parts are never
  found by `objectName`.
- A text part is exactly its line (see the next rule), an icon part the square of the
  icon's size.
- Text in a control has a style of `Theme.textTheme`: its `font`, `Text.FixedHeight` with
  the style's `pixelLineHeight`, and the paddings of `TextLeading`
  ([decision 0009](docs/decisions/0009-text-in-whole-pixel-lines.md)). `Label` does this by
  itself.
- Hover is for the mouse only: nothing shows hover under a finger. A control's state layer
  takes `hovered` from a `HoverSensor`, never from the control's own `hovered`.
- State feedback (hovered, focused, pressed, the ripple) is a `StateLayer` over the
  container. Exception: `TextField` shows hover as the theme's hover color blended over a
  filled field's fill, because the source has no ink on a text field. Elevation is an
  `ElevationShadow` behind it.
- Sizes follow `Theme.visualDensity` (`adjustedWidth()`, `adjustedHeight()`) and
  `Theme.tapTargetSize` with `Theme.minInteractiveDimension`.
- A popup is `popupType: Popup.Item`
  ([decision 0010](docs/decisions/0010-theme-propagation-and-popups.md)). A popup follows
  the theme of its parent item, before and after it opens, and the window's when its
  parent is null or the window's overlay
  ([decision 0017](docs/decisions/0017-popups-follow-their-parent.md)); one that must
  differ sets `Theme` on itself:

  ```qml
  Popup {
      Theme.brightness: Theme.Dark
  }
  ```

- Every value carries the file and line of the pinned source (see "Code derived from
  other projects"). A value that is the same number as a token is taken from the token
  singleton only where the control's own defaults in the source have that number.
- Time comes from Qt Quick animations only: no wall clock and no timer that steps what is
  drawn. An animation driver can then step the scene, which the pixel tests of
  animations and the image comparison at time points rely on.

## CMake

- The module is one `qt_add_qml_module` in `src/material3/CMakeLists.txt`. Nobody edits its
  lists: content comes from parts (below).
- Platform sources are selected in CMake (`if(IOS)`), not with `#ifdef` in shared code.
- Options and cache variables are prefixed `MATERIAL3_`.
- No path of a machine in any file. What depends on the machine is a cache variable with
  an empty default.
- A QML module that imports `Material3` names the target, `DEPENDENCIES TARGET Material3`
  in its `qt_add_qml_module`, as the gallery does: qmllint and the QML tooling then find
  the module without an `IMPORT_PATH`. What is no QML module (the lint target of the Qt
  Quick tests, tools outside the build) uses the cache variable `MATERIAL3_QML_IMPORT_PATH`.

## Parts

The module `Material3` is one static library, but its content is contributed by parts, so
that independent work does not meet in one file
([decision 0011](docs/decisions/0011-one-module-made-of-parts.md)). A part is a directory
`src/material3/<part>/` with a file `part.cmake` that calls `material3_add_part()` once
(the part below is made up, to show every argument):

```cmake
# src/material3/shapes/part.cmake
material3_add_part(
    SOURCES shapeborder.h shapeborder.cpp      # C++; QML_ELEMENT types become module types
    QML_FILES RoundedShape.qml                 # QML types, named after their files
    QML_SINGLETONS Shapes.qml                  # the same, as singletons (pragma Singleton)
    RESOURCES images/corner.png                # found at qrc:/qt/qml/Material3/shapes/images/corner.png
    QML_DEPENDENCIES QtQuick.Shapes            # QML modules the C++ types refer to
    PRIVATE_LIBRARIES Qt6::Svg                 # what the part's code links (also PUBLIC_LIBRARIES)
    OBJECT_LIBRARIES SomeCopiedCode            # object libraries from third_party/, see below
    SHADERS corner.frag                        # found at qrc:/qt/qml/Material3/shapes/corner.frag.qsb
    NO_FP_CONTRACT_SOURCES shapeborder.cpp     # of SOURCES: no fused multiply-add (below)
)
```

- File names are relative to the part's directory. Every argument is optional.
- `src/material3/CMakeLists.txt` finds every `*/part.cmake` by itself. Adding a part is
  adding a directory; CMake configures again on the next build.
- A QML file is registered under its plain type name whatever its directory: `import
  Material3` gives `RoundedShape`, and a control file is found by Qt Quick Controls as
  the style's control. (The files get the resource alias of their bare name, because a
  style's files have to lie side by side in the module's directory.)
- A part includes its own headers by their bare name (`#include "theme.h"`), headers of
  another part and tests as `"<part>/<header>.h"` (`#include "theme/theme.h"`).
- A part that needs a package the module does not look for yet calls `find_package()` in
  its `part.cmake`, before `material3_add_part()`.
- A part that uses a copy of another project's code in `third_party/` adds that directory
  in its `part.cmake` (`add_subdirectory`), where it is an object library, and names the
  target as `OBJECT_LIBRARIES`: the objects become part of the module's library, so an app
  links nothing else, and the part's code can include the headers. See
  `src/material3/color/part.cmake`.
- `part.cmake` runs before the module's target exists. What needs the target is an
  argument of `material3_add_part()`, which hands it on once the target is there; extend
  the function when a part needs something new of that kind.
- Code that talks to one platform directly is C++ under that platform's macro
  (`#ifdef Q_OS_IOS`), with the system's library in `PRIVATE_LIBRARIES` under the platform's
  condition in `part.cmake` (`if(IOS)`). It is no Objective-C: a new language would have to
  be enabled in every app that links the module (CMake 4.4 and below, policy CMP0220), so
  iOS is reached through the Objective-C runtime. The module's only such code is the
  pasteboard question in `src/material3/textfield/clipboardstatus.cpp`. Other platform
  answers come from Qt; add such code only where Qt has none.
- `SHADERS` are the sources of shaders in Qt's Vulkan-style GLSL (`.vert`, `.frag`). They
  are compiled with `qt_add_shaders` when the module is built and are resources of the
  module's library: a `ShaderEffect` of the part names one as
  `"qrc:/qt/qml/Material3/<part>/<file>.qsb"`. Qt's ShaderTools module is needed for
  building only (its tool `qsb`); nothing links it.
- `NO_FP_CONTRACT_SOURCES` names the C++ files of the part whose arithmetic has to round as
  the source's does, operation by operation: GCC and Clang compile them with
  `-ffp-contract=off`, so that a multiplication and an addition are not made one fused
  operation, which rounds once and can give another number (and, for a spring, another
  solution: `src/material3/spring/springsimulation.cpp`). Such a file also carries the
  pragmas that say the same, above its first include, for a build that does not go through
  this CMake and for MSVC. The arithmetic lies in the `.cpp`, not in a header that other
  files include.

The existing parts:

| Part | What |
|---|---|
| `accessibility` | Not for apps: the singleton `FadedIn`, with which a popup whose contents fade in tells iOS that they are there (`Menu`), and `TellsChecked`, with which a button that is selected or not tells each platform so in the way it hears (the segments of `SegmentedButton`, `TabButton`, `NavigationDestination`, `NavigationRailDestination`, `FilterChip`, `ChoiceChip`, `InputChip`, and a checkable `FilledButton`, `OutlinedButton` or `ElevatedButton` of Material 3 Expressive through `ButtonToggle`) |
| `theme` | The attached type `Theme` |
| `controls` | The controls of the style: `ApplicationWindow`, `Page`, `Label` |
| `color` | The value type of `Theme.colorScheme` (baseline and seed schemes), the singleton `ElevationOverlay`; the type `ImageSeed`, the seed color of an image, with it as a function for C++ code (`imageseedcolor.h`). Not for apps: the source's arithmetic with colors (`colormath.h`), the colors of an image (`colorquantizer.h`) and which of them is the seed (`colorscore.h`) |
| `typography` | The value types of `Theme.textTheme`, with the fifteen styles and their emphasized variants of Material 3 Expressive, and the singleton `TextLeading` |
| `density` | The value type of `Theme.visualDensity` |
| `motion` | The singletons `Durations` and `Easings`; for C++ code, the framework's curves that several parts evaluate (`curves.h`: `ThreePointCubic`, `Curves::easeInOutCubicEmphasized`). Not for apps: `AnimationController`, the source's controller on the clock of a control, and `MotionClock`, the one animation that moves the toggles, the expansion tiles, the expansion panels, the steps of a `Stepper`, the arrows of a `DataTable` and the colors of the list tiles, and whether somebody sees a change that would move (`itemseen.h`) |
| `spring` | The singleton `Springs`, the springs of Material 3 Expressive, with the value type `springDescription` and `Springs.spring(scheme, role)`, the spring of a role under a motion scheme; for C++ code, the framework's `SpringDescription` and `SpringSimulation`, where a spring is at a time (`springsimulation.h`). Not for apps, and what a component of Material 3 Expressive moves by: `SpringController` (`springcontroller.h`), a value that a spring moves to an end that may change on its way, without bounds, which the motion object that owns it makes with its first way of that level and advances on its clock; `Springs::expressiveScheme()` and `expressiveSpring()` (`springs.h`), which tell such an object the motion scheme of the theme around it when that has Material 3 Expressive, asked when a way begins and never made, and `Springs::motionScheme()`, the scheme whatever the level, for a component that is the same in both (with Material 3 the standard scheme where an app has set none); `SpringMotion` (`springmotion.h`), such a value on the clock of the part `motion` for a part written in QML, and `SpringParts`, the component of it, of which a component makes one when it first moves with that level |
| `gesture` | Not for apps: `DragFilter`, a press that may become a tap or a sideways drag as the source's recognizers see it, an event filter on a control, and `PressTimer`, its press timeout; `Switch`, `Slider` and `SwipeableListItem` use them; `PointerVelocity`, the port of Android's velocity tracker that gives a drag's velocity at its release, with the drag helper's fling clamp, and `ReleaseVelocity`, which feeds it from the events of an item's window for the pointer handlers of `SideSheet`; `ComposeVelocity` (`composevelocity.h`), the port of Jetpack Compose's own velocity tracker, which gives the velocity a component of Material 3 Expressive hands a spring when a drag lets go, and which `ReleaseVelocity` gives when its `tracker` is `ReleaseVelocity.Compose`; `ScrollFling` (`scrollfling.h`), the velocity with which the source's scroll views are let go, by the platform, which `ReleaseVelocity` gives to `TabBarView` and `CarouselView`; `isDragOf()` (`fingerway.h`), whether a slanting finger is theirs or a list's; `LateDrag` (`latedrag.h`), which ends a finger that is lifted before its drag has reached their `Flickable`; `NoPointer`, the `containmentMask` of an item that the pointer does not find; `VerticalDrag`, the drag up and down that moves a sheet (the two handlers with the slops of their devices, the press that may become a drag, and whether a press lies on a Flickable that scrolls), for `BottomSheet` and `DraggableScrollableSheet`, with `TouchpadPan` (`touchpadpan.h`), two fingers on a touchpad as such a drag, from Qt's wheel events with a scroll phase |
| `shape` | The singleton `Shapes` |
| `elevation` | The singleton `Elevations` |
| `state` | The singleton `StateLayers` |
| `icons` | `Icon`, the tables of icon names and the icon fonts, those of Material Symbols Rounded included (`Theme.iconSet`, decision 0038) |
| `animatedicon` | The extra type `AnimatedIcon`, an icon that turns into another one as its `progress` goes from 0 to 1, and `AnimatedIcons`, the names of those there are (`PlayPause`, and `PlayPauseMorph`, which the source does not have; `playpause.h`). An `IconButton` takes one as its `animatedIcon`. Not for apps: `AnimatedIconFrame` (`animatediconframe.h`), what is drawn at a progress, with its paths as functions; the data is generated (`tools/animated_icons`) |
| `ink` | `StateLayer`, with the ripple (`rippleColor` for a splash color of its own); `HoverSensor`, the hover of a mouse and never of a finger. Not for apps: `InkOnNeed`, which makes a control's `ControlInk` (or a `ListTileInk`) with the first hover, focus or press |
| `shadow` | `ElevationShadow` |
| `buttons` | `TextButton`, `FilledButton`, `OutlinedButton`, `ElevatedButton`, `IconButton`, `FloatingActionButton` (its four types by `type`: `FloatingActionButton.Regular`, `.Small`, `.Large`, `.Extended`); `ButtonSizeVariant`, `ButtonShapeVariant` and `IconButtonWidthVariant`, the values of a button's `sizeVariant` and `shapeVariant` and of an `IconButton`'s `iconButtonWidth` under Material 3 Expressive. Not for apps: `ButtonGeometry`, `ButtonContainer`, `ButtonInk` and `ButtonContent` (whose label a button may shift and whose icon it may scale and fade, as the segments of a `SegmentedButton` of Material 3 Expressive do), what the six are made of; `ExpressiveLabelButton` (`expressivelabelbutton.h`), what the label buttons of Material 3 Expressive have per size and shape, as functions, and `ExpressiveIconButton` (`expressiveiconbutton.h`), the same of an `IconButton` per size, width and shape; `ButtonShapeMotion` (`buttonshapemotion.h`), the shape of a container on its way from one to the next, with the rules as functions; `CornerShapeMotion` (`cornershapemotion.h`), a shape of four corners on its way as Compose Material 3 moves the shape of its toggle button, with its corner sizes, for the buttons of a connected `MaterialButtonGroup` and of a `SplitButton`; `ButtonToggle`, what a `FilledButton`, an `OutlinedButton` or an `ElevatedButton` of Material 3 Expressive that is checkable tells assistive technology; `ButtonParts`, the components of what a container makes when it is first needed |
| `buttongroup` | From Compose Material 3 (decision 0032): the extra type `MaterialButtonGroup` on `Item`, the button group of Material 3 Expressive, standard and connected, and the attached type `ButtonGroupItem` of its children (`weight`, `animateWidth`, `compressionLimit`, `alignment`). Parts: `overflowItem` (the indicator of what does not fit, null until it is first needed), `menu` (its menu, null until it is first opened); the children are the group's `children`. Not for apps: `ButtonGroupLayout` (`buttongrouplayout.h`), the item it is built on, which places the children, lets a pressed one grow and shapes the buttons of a connected group, and `ButtonGroupMeasure` with `ButtonGroupPress` (`buttongroupmeasure.h`), its arithmetic as a function and the pressed animation of a child |
| `segmentedbutton` | The extra type `SegmentedButton` with its segments declared as `ButtonSegment`. Parts: `background` (the outline), `itemAt(i)` the button of a segment with its `background` (the fill as clipped), `labelItem`, `iconItem`; `dividerAt(i)`. Not for apps: `SegmentedButtonSegment`, which with Material 3 Expressive moves its label and its icons by springs, from Compose Material 3 |
| `chip` | The extra types `Chip`, `ActionChip`, `ChoiceChip`, `FilterChip` and `InputChip`, each a `RawChip` on `T.Button` with defaults of its own. Parts: `background` (the container), `labelItem`, `avatarItem` (the item given as avatar), `checkmarkItem` (the square of the check mark), `deleteIconItem` (the square of the delete icon), the last three null while there is none; `deleteButtonItem`, the delete button of a chip that can be deleted, for the states of the comparison's scenes. Not for apps: `RawChip`, `PassiveChip`, one that may take no tap (`Chip`, `InputChip`), `ChipDefaults`, what a type is with its colors and elevations for the states, `ChipContainer` with `ChipInk`, `ChipContent`, `ChipLayout` (`chiplayout.h`), the layout of a chip as a function, with the strip that takes the taps of the delete button, `ChipMotion` (`chipmotion.h`), what moves in a chip, with the curves as functions, and with Material 3 Expressive the springs of its two slots, from Compose Material 3, and `ChipDeleteButton` with `ChipDeleteInk`, the button over the end of a chip that can be deleted and what shows its states |
| `listtile` | `ListTile`, `SwitchListTile`, `CheckboxListTile`, `RadioListTile`, with the layout of a tile as a function (`listtilelayout.h`). Not for apps: `ListTileSurface` (`listtilesurface.h`), a container that makes the feedback of the states when it is first needed, and `ListTileTexts` (`listtiletexts.h`), the colors of the title and the subtitle and their fade, which with Material 3 Expressive is a spring's, from Compose Material 3, with `ListTileLabel` (`listtilelabel_p.h`) the style of a `Label` beside them |
| `reorderablelistview` | The extra types `ReorderableListView` on `ListView`, `ReorderableDragStartListener` and `ReorderableDelayedDragStartListener`. Parts: `proxyItem` (what lies behind the dragged row, else null), `handleAt(i)` (a row's drag handle, with `iconItem`), `reorderArea`. Not for apps: `ReorderArea` (`reorderarea.h`), which follows the press, keeps and moves the rows and scrolls at the edges; `ReorderMath` (`reordermath.h`), the places; `ReorderShift` and `ReorderProxyMotion` (`reordermotion.h`), the way of a row and the look of the dragged one; `ReorderableListHandle`, `ReorderableListProxy`, `ReorderableListOverlay`. |
| `switch` | The style's `Switch`: the track and the thumb with their motion, the radial reaction and the drag; icons in the thumb still open. Parts of `SwitchIndicator`: `trackItem`, `outlineItem`, `thumbItem`, `reactionItem` (null until it is first shown). Not for apps: `SwitchMotion` (what is shown at a moment, with the curves as functions, and with Material 3 Expressive the spring of the thumb, from Compose Material 3), `SwitchInput` (its tap and drag on `DragFilter`, `switchinput.h`) |
| `slider` | The style's `Slider`, continuous and discrete, with the secondary track and the value indicator. Parts: `trackItem` (the background, a `SliderTrack` with `activeItem`, `inactiveItem`, `secondaryItem`, `ticks`), `thumbItem` (the handle), `overlayItem` and `valueIndicatorItem` (null until they are first shown). Not for apps: `SliderTrack`, `SliderThumb`, `SliderValueIndicator`, `SliderMotion` (what is shown at a moment, with the rules as functions), `SliderInput` (its press, tap and drag on `DragFilter`, `sliderinput.h`). The style's `RangeSlider` with `trackItem` (`RangeSliderTrack` with `leftItem`, `activeItem`, `rightItem`, `ticks`), `firstThumbItem`, `secondThumbItem` and `valueIndicatorsItem` (null until first shown), and its `RangeSliderMotion` and `RangeSliderInput`. What the two share: `SliderMotionBase`, `SliderTrackBase`, `SliderOverlay`, `SliderValueIndicatorBase` |
| `toggle` | Not for apps: `ToggleMotion`, what moves in a check box and a radio button: the way between off and on and the radial reaction, on the one clock of the part `motion`, and with Material 3 Expressive the springs of the mark, the dot and the colors, from Compose Material 3 |
| `checkbox` | The style's `CheckBox`: the box, the check mark and the dash, the error colors, the toggle animation and the radial reaction. Parts of `CheckBoxIndicator`: `boxItem`, `sideItem`, `checkItem`, `reactionItem`. Not for apps: `CheckMarkOutline` (`checkmarkoutline.h`), the outline of a check mark's stroke as a function, which is filled where the source strokes; the check mark of a `FilterChip`, a `ChoiceChip` and an `InputChip` is drawn by it too |
| `radio` | The style's `RadioButton`: the ring, the dot and the radial reaction, and the keyboard of a group. Parts of `RadioIndicator`: `ringItem`, `dotItem`, `reactionItem` (the last two null until they are first seen). Not for apps: `RadioLook` (`radiolook.h`), what a radio button shows at a moment, and `RadioChoice` (`radiochoice.h`), the arrow keys and the one stop of the Tab key |
| `itemdelegate` | The style's `ItemDelegate`: the row of a one-line `ListTile` with the template's `text` and `icon.name` (container `ListTileSurface`, content `ListTileContent` of the part `listtile`). Parts: `background`, `labelItem`, `iconItem` (both null when an app replaced `contentItem`) |
| `expansionpanel` | The extra types `ExpansionPanelList` and `ExpansionPanel`. Parts of a panel: `background` (its surface), `headerItem` (the row of the header with the arrow), `tapItem` (null without `canTapOnHeader`), `expandIconItem` (the arrow, an `IconButton`), `bodyItem` (the box of the body, not visible while closed). Not for apps: `ExpansionPanelsLayout` and `ExpansionPanelFrame`, the items the two types are; `MergeableMaterial` (`mergeablematerial.h`), the gaps, corners and dividers between the panels, and `ExpansionPanelMotion` (`expansionpanelmotion.h`), what moves in one, both as numbers; `ExpansionPanelHeader` and `ExpandIcon`, what takes the taps |
| `expansiontile` | The extra type `ExpansionTile`. Parts: `headerItem` (its `ListTile`, with the parts of one; `trailingItem` is the arrow), `bodyItem` (the box of the content, null while closed). Not for apps: `ExpansionFrame` (`expansionframe.h`), its size, its content and its motion, with the curves as functions |
| `badge` | The extra type `Badge` on `Item`. Parts: `background` (the dot or the stadium), `labelItem`, both null while they are not drawn |
| `card` | The extra type `Card` on `T.Pane`, in three kinds (`variant`). Parts: `background` (the surface, without the margin), `outlineItem` (the line of the outlined card, null for the others) |
| `carousel` | The extra type `CarouselView` on `Item`: a row of items that is scrolled, by one length or by weights. Not for apps: `CarouselGeometry`, where the items lie for a place of the scroll (`carouselgeometry.h`), `CarouselFlow` (`carouselflow.h`), which makes, places and releases them and lets the carousel come to rest, `CarouselItemPicture` and `CarouselItemButton`, what is painted for an item and what takes its taps, and `carouselitem.frag`, which cuts the items to their corners out of one picture of all of them |
| `circleavatar` | The extra type `CircleAvatar` on `Item`. Parts: `background` (the circle), `labelItem` (null without a text), `backgroundImageItem` and `foregroundImageItem` (null without an image). Not for apps: `CircleAvatarImages`, an image cut to the circle and those it fades over |
| `datatable` | The extra types `DataTable`, `DataColumn`, `DataRow`, `DataCell` and `PaginatedDataTable`, the singleton `TableColumnWidths` with the value type `tableColumnWidth`, and the groups `StateColors` and `TableBorder`. Parts: of a table `headingDividerItem`, `headingCheckBoxItem`, `borderItem` (the last two null while there is none), of a paginated one `headerItem`, `titleItem`, `tableItem`, `footerItem` (with its buttons and texts), of a column `labelItem`, `arrowItem`, of a row `fillItem`, `dividerItem`, `checkBoxItem`, of a cell `labelItem`, `editIconItem`, and of the last three `buttonItem` and `inkItem()`, null until something reacts or is touched. Not for apps: `DataTableLayout`, `DataColumnFrame`, `DataRowFrame` and `DataCellFrame`, the items the four types are, on `DataTablePart`; `TableLabel`, what stands in a cell; `DataTableButton`, `DataTableInk`, `DataTableCheckBox`, `DataTableDivider`, `SortArrow`, `TableBorderLines`; `DataTablePages`, which rows a `PaginatedDataTable` shows, `PaginatedTableHeader`, `PaginatedTableFooter`, `RowsPerPageButton`, `SidewaysView`, a row that scrolls sideways and brings what the Tab key reaches into sight |
| `divider` | `Divider` and `VerticalDivider` |
| `progress` | `LinearProgressIndicator` and `CircularProgressIndicator`, with what they paint as functions of time (`progressmotion.h`) |
| `refreshindicator` | The extra type `RefreshIndicator`. Part: `indicatorItem` (the circle with its margin, null while there is none). Not for apps: `RefreshPull` (`refreshpull.h`), the states of a pull, on which it is built, `RefreshProgressIndicator`, the circle, and what that paints as functions (`refreshcircle.h`) |
| `loadingindicator` | The extra type `LoadingIndicator` on `T.ProgressBar`, the loading indicator of Material 3 Expressive, with what it paints as functions of its value and of time (`loadingindicatormotion.h`). Parts: `background` (the container, shown only when `contained`), `indicatorItem` (the square of the active indicator, in which the shape is drawn) |
| `polygon` | The shapes of Material 3 Expressive: `MaterialShapes`, the names of the 35 shapes, and the extra type `MaterialShape`, an item that fills one or is on the way between two. For C++ code the shapes as geometry: `RoundedPolygon`, a polygon with rounded corners as cubic curves (`roundedpolygon.h`, `cubicbezier.h`), `Morph`, the way from one to another (`morph.h`), `MaterialShapes::polygon()` (`materialshapes.h`) and where the curves of a shape lie in a rectangle (`materialshapeborder.h`). Not for apps: `MaterialShapePath`, through which the item's QML file reads that, and `shapepoint_p.h`, the arithmetic of a point for the files of this part |
| `outline` | `Outline`, the stroke of a rounded rectangle as the original's renderer draws it, with its coverage as a function (`outlinecoverage.h`) |
| `textfield` | The style's `TextField` with the source's `InputDecoration` laid flat on it. Parts: `background` (container, ends above the supporting text), `labelItem` (the label's scaled box), `inputItem` (the editable line), `supportingItem`, `prefixItem`, `prefixIconItem`, `suffixIconItem`, `indicatorItem` (the underline as drawn; for an outline the container, drawn by `Outline`), `selectionItem` (the highlight the field draws itself), `startHandleItem` and `endHandleItem` (the drawn handles of a selection with `Theme.StyleControls`, not turned, null while there are none; also in the other two). The extra type `MultilineTextField`, the same for several lines, with `editor` (Qt's `TextArea`) and `flickable`; its `inputItem` is the part of the text that shows, and `hintItem` the hint. The extra type `SelectableText` on `T.TextArea`, a text to read and select, without parts. Not for apps: `TextFieldDecoration`, `TextFieldContainer`, `TextFieldCursor`, `LineLayout` (`linelayout.h`), the style's line height in a `TextEdit`, `EditorLines` (`editorlines.h`), what the `TextArea` of both has otherwise than Qt's, and `TextSelectionHandles` (reachable as `selectionHandles`, through which the comparison's scenes reach their states and the toolbar as `selectionHandles.toolbar`), what the gestures do for the handles and the toolbar of a selection, with `TextSelectionHandle`, one handle, `TextSelectionToolbar`, the toolbar of a finger, `DesktopTextSelectionToolbar`, the menu of a pointer, and `TextSelectionToolbarButton`, a button of either, and `ClipboardStatus` (`clipboardstatus.h`), whether the clipboard has a text for their Paste button, which asks UIKit's pasteboard on iOS (the module's only code that talks to iOS directly), `TextMagnifier`, the magnifier of a selection with its shader (reachable as `selectionHandles.magnifier`, its `lensItem` the comparison's part `container`, null while there is none), on iOS `CupertinoTextMagnifier`, `CupertinoTextSelectionToolbar` and `CupertinoTextSelectionToolbarButton`, cupertino_ui's magnifier, toolbar and button, drawn with `cupertinoshape.frag` (decision 0024), and `LongPressDrag` (`longpressdrag.h`), the finger of a long press that is held on a text |
| `searchbar` | The extra type `SearchBar` on `T.TextField`, the source's search bar, built of the inside of the part `textfield` as the style's `TextField` is. Parts: `background` (the box of the surface, which it draws with its shadow inside), `leadingItem`, `trailingItem` (the row of the trailing items), `inputItem`, `hintItem`, `selectionItem`, `startHandleItem`, `endHandleItem`. And `SearchAnchor` on `Item` with the search view it opens. Parts: `barItem`, `popup`, `viewItem`, `headerItem`, `dividerItem`, `suggestionsItem` (null while the view does not exist). Not for apps: `SearchBarConstraints`, `SearchViewContent` (what the view shows, in the forms of both levels), `searchviewmotion.h` (the singleton `SearchViewMotion`: its fades and rectangles as functions) |
| `autocomplete` | The extra type `Autocomplete`, a text field that offers options for its text. Parts: `fieldItem` (the field in use), `optionsItem` (the surface of the list, or the item of `optionsViewBuilder`; null while the options do not show), `optionAt(i)` (a row, with `labelItem` and `highlightItem`; null for one that is scrolled away). Not for apps: `AutocompletePopup`, the place of the options over the page, `AutocompleteOptions`, the list, and `AutocompleteOption`, a row of it |
| `dropdownmenu` | The extra type `DropdownMenu`, a text field with a menu of its choices, on `TextField`, `IconButton` and `MenuAnchor`, and `DropdownMenuEntry`, the description of one. Parts: `fieldItem`, `buttonItem` (the button at its end, null without one), `menu`, `entryAt(i)` (an entry the menu shows now, with the parts of a `MenuItem` and `markItem`, the ground of the highlight). Not for apps: `DropdownMenuItem`, an entry in the menu, and the singleton `DropdownMenuParts`, the filter, the search and the widths as functions |
| `reveal` | `CaretReveal`, which scrolls the Flickables around a text input so that the line being edited shows, and the singleton `Reveal`, where a Flickable has to stand for a part of it to show, with the arithmetic as functions (`reveal.h`). Not for apps: `FlickableScroll` (one Flickable on its way, in a time along a curve or by a spring, also for the tab bar and the carousel), `FlickableVelocity` (`flickablevelocity_p.h`), the velocity with which a finger lets a Flickable go, and `giveUpFocus()` (`hiddenfocus_p.h`), for what is hidden with the focus in it |
| `dialog` | The style's `Dialog` and `DialogButtonBox`, the extra types `AlertDialog`, `SimpleDialog` and `SimpleDialogOption`. Parts: `background`, `iconItem`, `titleItem`, `contentTextItem`, an option's `labelItem`; buttons through `footer.itemAt(i)`. Not for apps: `PointerMask` (`pointermask.h`), which keeps the pointer from everything in an item while it goes and gives each item its own mask back, `SimpleDialogRows`, the rows of a `SimpleDialog`, `DialogHeader`, `DialogBarrier` (also the bottom sheet's scrim), `DialogSizeMotion` (`dialogsizemotion.h`), the size of a dialog on the way to another one (`DatePickerDialog`), in 200 ms or, for a change between `beginChange()` and `endChange()`, by a spring, `DialogButtonBoxLayout` |
| `bottomsheet` | The extra type `BottomSheet` on `T.Popup`, the source's modal bottom sheet. Parts: `background` (the surface where it is at the moment), `dragHandleItem` (the bar of the drag handle). The extra type `StandardBottomSheet` on `Item`, the persistent bottom sheet of the source's `Scaffold`, an item of the page that holds a `DraggableScrollableSheet`. Part: `background` (the surface). Not for apps: `BottomSheetSurface`, the surface of both with the drag handle, `BottomSheetMotion`, the modal sheet's motion as numbers; with Material 3 Expressive the modal sheet moves by two `SpringMotion`s, as Compose Material 3 assigns the springs (`BottomSheet.qml`) |
| `draggablescrollablesheet` | From the framework's widgets library (decision 0031): the extra type `DraggableScrollableSheet` on `Item`, a sheet at the bottom of its room that a finger drags between sizes, with the source's controller as its own `size`, `pixels`, `animateTo()`, `jumpTo()` and `reset()`. No parts: it draws nothing. Not for apps: `DraggableSheetExtent` (`draggablesheetextent.h`), its sizes and its snap as functions |
| `drawer` | The control `Drawer`, the source's `Drawer` with its `DrawerController`, on `T.Popup` and not on Qt's `T.Drawer`, whose drag and position cannot be the source's (`Drawer.qml` says why). Part: `background` (the surface where it is at the moment). Not for apps: `DrawerMotion` (`drawermotion.h`), how far it is out, with the source's flings and with Material 3 Expressive Compose's springs, and `DrawerDrag`, the horizontal drag with the source's slops and velocity |
| `sidesheet` | The extra type `SideSheet`, from mdc-android (decision 0025): standard (an item of the page), `coplanar`, `detached`, and `modal` (a `T.Dialog` popup in it). Parts: `background` (the surface where it is at the moment), `headlineItem`, `backButtonItem`, `closeButtonItem`, `actionsItem`, `contentItem`; `popup`. Not for apps: `SideSheetMotion` (`sidesheetmotion.h`), its numbers and rules as functions |
| `menu` | The style's `Menu`, `MenuItem`, `MenuSeparator`, `MenuBar`, `MenuBarItem`, the extra types `PopupMenuButton`, `MenuAnchor` and, from Compose Material 3 (decision 0032), `MenuGroup`, a group of entries. Parts: the menu's `background` and `surfaceItem` (the rectangle drawn in the surface color), with Material 3 Expressive its `groupCount` and `groupItemAt(i)` (the surface of a group); `MenuItem.labelItem`, with that level also its `containerItem` (the container, which its `background` holds within the insets), `iconItem`, `supportingItem`, `trailingLabelItem` and `trailingIconItem`; in a menu of a bar or an anchor `iconItem`, `toggleItem` (the box or the ring), `trailingLabelItem` and `trailingIconItem`, and `arrowItem` of an entry with a submenu; `MenuSeparator.dividerItem`, the button's `background`, `MenuBar.surfaceItem`, `MenuBarItem.labelItem` and `iconItem`. Not for apps: `MenuPanel` (the place of submenus and of such menus, the texts of shortcuts), `MenuPanelContent` and `MenuPanelInk`, `MenuEntries`, `MenuMotion`, `MenuEntryTracker`, `MenuGroupEdge` (the separator between two groups) and `MenuGroupTitle` with `menugroups.h`, and what only Material 3 Expressive has, made on first need by the components of `MenuParts`: `MenuSurfaces`, `MenuGroupSurface`, `MenuItemContainer`, `MenuItemContent`, `MenuShapeMotion` |
| `snackbar` | The extra type `SnackBar` on `T.Popup` and the extra type `SnackBarMessenger`, an object that shows messages one after the other in one of them (`snackBar`). Parts: `background` (the sliding surface at a moment), `labelItem`, `actionItem` (the painted box of the action), `closeIconItem` (the 24 square). Not for apps: `SnackBarMargin`, `SnackBarMotion`, `ItemParent` (`itemparent.h`), an object that knows the item it is declared in |
| `materialbanner` | The extra type `MaterialBanner` on `Item`. Parts: `background` (the surface, without the room below it), `labelItem` |
| `appbar` | The extra type `AppBar` on `T.ToolBar`, and the extra types `BackButton` and `CloseButton` (`IconButton`s). `SliverAppBar`, an `AppBar` that follows a list, with `FlexibleSpaceBar` and `FlexibleSpaceBarSettings`. Parts: `background`, `titleItem`, `leadingItem`, `actionsItem`; `expandedTitleItem` of `SliverAppBar`; `titleItem` of `FlexibleSpaceBar`. Not for apps: `SliverPersistentHeader` (`sliverpersistentheader.h`), how high the bar is and where it stands while the list scrolls, and `AppBarSliver`, what a `SliverAppBar` tells the `AppBar` it is built on |
| `bottomappbar` | The extra type `BottomAppBar` on `T.ToolBar`. Part: `background` |
| `navigationbar` | The extra types `NavigationBar` on `T.TabBar` (`labelBehavior`, `primary`) and `NavigationDestination` on `T.TabButton`. Parts: the bar's `background`, a destination's `indicatorItem` (null while it is not drawn), `iconItem`, `labelItem`. Not for apps: `NavigationMotion` (`navigationmotion.h`), what moves in a destination, with the curve and the rules as functions, and with Material 3 Expressive the springs of a destination, from Compose Material 3, and `NavigationIcon`, the icon box with the indicator and the ink; the part `navigationrail` uses both |
| `navigationrail` | The extra types `NavigationRail` on `T.Pane` (`labelType`, `extended` with `extendedProgress`, `leading`, `trailing`, `primary`) and `NavigationRailDestination` on `T.TabButton`. Parts: the rail's `background`, `flickable` and `tabListItem`, a destination's `indicatorItem` (null while it is not drawn), `iconItem`, `labelItem` (null while the rail shows no labels). Not for apps: `NavigationRailDestinations` (`navigationraildestinations.h`), the column of the destinations with the choice and the way between the two widths. What moves in a destination and its icon box are the part `navigationbar`'s |
| `navigationdrawer` | The extra types `NavigationDrawer` on `Drawer` and `NavigationDrawerDestination` on `T.AbstractButton`. Parts: the drawer's `flickable`, a destination's `indicatorItem` (null while it is not drawn), `iconItem`, `labelItem`. The indicator is moved by the `NavigationMotion` of `navigationbar`, with the source's motion at both levels |
| `tabs` | The style's `TabBar` (`variant`, `scrollable`) and `TabButton`, the extra type `TabBarView` and the attached type `TabPage` of its pages. Parts: the bar's `indicatorItem` and `dividerItem`, a tab's `labelItem`, `iconItem` and `background` (null until its first hover, focus or press). Not for apps: `TabPages` (`tabpages.h`), on which the `TabBarView` is built, `TabStrip` and `TabLook` (`tabstrip.h`), the arithmetic as functions of a place between two tabs (`tabmotion.h`); with Material 3 Expressive `TabStrip` moves the indicator, the colors and the view by springs, from Compose Material 3 |
| `scrollbar` | The style's `ScrollBar` and `ScrollIndicator`. Parts: `thumbItem` and the `ScrollBar`'s `trackItem` (null until they are first seen). Not for apps: `ScrollbarLook` (`scrollbarlook.h`), what a bar shows and when, `ScrollbarInput` (`scrollbarinput.h`), its presses, with `ScrollbarFinger`, the arithmetic as functions (`scrollbargeometry.h`), `ScrollbarThumb`, `ScrollbarTrack` |
| `wrap` | The extra type `Wrap`. Not for apps: `WrapLayout`, its layout, and `ChildLayout` (`childlayout.h`), an item that places its children and watches them, also for a `DataTable`, a `MaterialButtonGroup`, a `FloatingActionButtonMenu`, an `ExpansionPanelList`, the contents of a floating toolbar and the row of a `FlexibleBottomAppBar`, and the source's `OverflowBar`: `OverflowRow` (`overflowrow.h`), the places as a function, also for the buttons of a dialog, and `OverflowBarLayout`, an item with it |
| `tooltip` | The extra type `Tooltip` on `T.Popup`. Parts: `background` (the box), `labelItem` (the lines of the message). Not for apps: `TooltipMotion` (the times, the fade and the place as functions), `TooltipCoordinator` (what all tooltips share: one at a time, a press anywhere, Escape, the long press that takes the press) |
| `splitbutton` | From Compose Material 3 (decision 0032): the extra type `SplitButton` on `Item`, the split button of Material 3 Expressive, a leading and a trailing button in four kinds (`variant`) and five sizes (`sizeVariant`). Parts: `leadingItem` and `trailingItem` (the two buttons, each with its container as `background`), `labelItem`, `leadingIconItem`, `trailingIconItem`, `checkedLayerItem` (the layer of the checked trailing button, null until it is first checked). Not for apps: `SplitButtonPart`, one of the two buttons, `SplitButtonDefaults` (`splitbuttondefaults.h`), the numbers of a size as functions, and `SplitButtonShape` (`splitbuttonshape.h`), the shape of one of the buttons on its way and the optical offset of its content |
| `stepper` | The extra types `Stepper` and `Step` (a description, as `ButtonSegment`), vertical and horizontal. Parts: `headerAt(i)` (the button of a step, with `iconItem`, `titleItem`, `subtitleItem`, `labelItem`), `bodyAt(i)` (the box of a content), `controlsItem`, `background` (the surface of a horizontal header, else null). Not for apps: `StepperFrame` (`stepperframe.h`), the item a `Stepper` is; `StepLook` (`steplook.h`), the motion of a step's icon and colors; `StepBody` and `StepSlot` (`stepbody.h`), the box of a content and the place of the app's item in it; `StepButton`, `StepHeader`, `StepTab`, `StepTabInk`, `StepIcon`, `StepTexts`, `StepControls`. |
| `datepicker` | The extra types `CalendarDatePicker`, `YearPicker`, `DatePickerDialog` and `InputDatePickerFormField`. Parts: `modeButton` (with `titleItem`, `arrowItem`), `previousButton`, `nextButton`, `pagesItem`, `dayItem(date)` (with `circleItem`, `numberItem`), `weekdayItem(column)`, `yearPicker`; of a `YearPicker` `listItem`, `yearItem(year)` (with `shapeItem`, `yearItem`); `DatePickerDialog` and `InputDatePickerFormField`, a `TextField`. Parts of the dialog, null while it is closed: `helpItem`, `dateItem`, `dividerItem`, `modeButton`, `calendarPicker`, `inputField`, `cancelButton`, `confirmButton`. Not for apps: `CalendarFormat` (`calendarformat.h`), how a date is written and read, and `DatePickerDialogBody` (`datepickerdialogbody.h`), what is in the dialog, which takes no pointer while the dialog closes; `DatePickerSlide` (`datepickerslide.h`), the calendar or the field of the dialog on its way in or out; `CalendarDays` (`calendardays.h`), a date as a number and what a month is; `CalendarRange`, `CalendarDates` and `CalendarYears` (`calendardates.h`), which dates there are, which one is chosen and what the keyboard goes to; `DatePickerPages`, the months and how they are turned; `DatePickerCell`, the fill and the colors of a day or a year; `DatePickerSlot`, the place of an app's item for a day; `DatePickerMonth`, `DatePickerDay`, `DatePickerWeekday`, `DatePickerYear`, `DatePickerModeButton`, `DatePickerInk` |
| `timepicker` | The extra type `TimePicker` and the value type `timeOfDay` (`timeofday.h`). Parts: `hourItem` and `minuteItem` (with `box`, `numberItem`), `amItem` and `pmItem` (with `box`, `labelItem`), `separatorItem`, `helpItem`, `dialItem` (with `circleItem`, `selectorItem`, `numberItem(index)`, `chosenNumberItem(index)`, with Material 3 Expressive `leavingNumberItem(index)`). Not for apps: `TimeFormat` (`timeformat.h`), how a language writes a time; `TimePickerModel`, what is chosen and being chosen; `TimeDial` (`timedial.h`), where the selector is and what the fingers do, with `TimePickerDial`, what is seen of it; `TimePickerNumber`, `TimePickerPeriod`, `TimePickerPeriodButton`, the controls above it, with `TimePickerBox`, their fill and ink. With Material 3 Expressive in the vibrant form of Compose Material 3 (decision 0032) |
| `fabmenu` | From Compose Material 3 (decision 0032): the extra type `FloatingActionButtonMenu` on `Item`, the FAB menu of Material 3 Expressive, with `FloatingActionButtonMenuItem`, an item of it, and `ToggleFloatingActionButton`, the button that opens it, each on `T.Button`. Parts: the menu's `button` and `itemAt(i)`; an item's `background`, `labelItem`, `iconItem` and `pictureItem` (what is drawn into a layer while the item fades); the button's `background`, `iconItem`. Not for apps: `FabMenuLayout` (`fabmenulayout.h`), the item the menu is built on, which places the items above the button and lets them come and go, and keeps an item that is not shown as the child of an item that is not visible, so that `visible` stays the app's, `FabMenuStagger` (`fabmenustagger.h`), the count by which they come one after the other, an animation of whole numbers as Compose Animation Core has it, with the estimate of a spring's duration as a function, and `ToggleFabMotion` (`togglefabmotion.h`), the checked progress of the button |
| `floatingtoolbar` | From Compose Material 3 (decision 0032): the extra types `HorizontalFloatingToolbar` and `VerticalFloatingToolbar` on `Item`, the floating toolbars of Material 3 Expressive (`expanded`, `colors`, `leadingContent`, `trailingContent`, `floatingActionButton` with `floatingActionButtonPosition`; the children are the content), `FloatingToolbarFloatingActionButton` on `T.Button`, the button beside one, and `FloatingToolbarVerticalNestedScroll` (`floatingtoolbarverticalnestedscroll.h`), an object that asks a toolbar to collapse and to expand as a `Flickable` scrolls. Parts: `background` (the container), `leadingItem`, `contentItem`, `trailingItem` (the boxes of the three contents, null while a content has never had anything), `floatingActionButton`; the button's `background` and `iconItem`. Not for apps: `FloatingToolbarContainer`, the container with its shadow, `FloatingToolbarLayout` (`floatingtoolbarlayout.h`), the item both are built on, which places the contents and lets the leading and the trailing one come and go as an `AnimatedVisibility` of Compose Animation does, or collapses the toolbar into its button by the expanded progress, and keeps what is not shown in a box that is not visible, so that `visible` stays the app's, and `FloatingToolbarSlot` (`floatingtoolbarslot.h`), the row or the column of one content |
| `flexiblebottomappbar` | From Compose Material 3 (decision 0032): the extra type `FlexibleBottomAppBar` on `T.ToolBar`, the docked toolbar of Material 3 Expressive, whose items share its width (`horizontalArrangement`, `expandedHeight`, `containerColor`, `contentColor`, `primary`). Part: `background`. Not for apps: `FlexibleBottomAppBarRow` (`flexiblebottomappbarrow.h`), its content item, which places the items by one of the two arrangements |
| `wavyprogress` | From Compose Material 3 (decision 0032): the extra types `LinearWavyProgressIndicator` and `CircularWavyProgressIndicator` on `T.ProgressBar`, the wavy progress indicators of Material 3 Expressive. Parts: `indicatorItem` (the box in which the track and the wave are drawn), the linear one's `stopIndicatorItem` (the dot at the end of its track, null while there is none). Not for apps: what they draw as functions of their numbers (`wavyprogressgeometry.h`: the wave, the piece of it that a progress shows, the track, the stop indicator, the star of the circular one and a path with the lengths along it), what moves in them as functions of time (`wavyprogressmotion.h`: the amplitude on its way, the wave's period, the keyframes of the indeterminate indicators, with Compose's tween, keyframes and cubic easing), and `LinearWavyProgressMotion` and `CircularWavyProgressMotion`, through which their QML files read both |
| `swipeablelistitem` | From Material's Android library (decision 0025): the extra type `SwipeableListItem` on `T.Control`, a row whose content (`swipeableItem`) is swiped sideways to reveal the buttons of a side, and `ListItemRevealLayout`, the buttons of one side (`startRevealLayout`, `endRevealLayout`). Part: `background` (the content's container where it is). Not for apps: `SwipeMotion` (`swipemotion.h`), the thresholds, the slides and the reveal as functions, and `SwipeArea` (`swipearea.h`), the item that follows the presses on the row, on `DragFilter` |
| `warmup` | `ShaderWarmup`, which draws once in every way of the style with the first picture of a window. Not for apps: `ShaderWays`, one item for each way |
| `viewinsets` | The singleton `ViewInsets`: `bottom`, the part of the window that the on-screen keyboard covers, measured from Qt's report unless an app assigns it (reset with `undefined`), with the measure as a function (`ViewInsets::keyboardInset()`). Not for apps: `KeyboardRoom`, the attached mark of a `Dialog` that moves out of the keyboard's way by itself |

## Code derived from other projects

- The versions of the sources are written down once, in `cmake/SourcePin.cmake`. Documents
  and tools refer to that file and do not repeat the versions. The headers of ported files
  name the version too, because a file has to say where it comes from by itself.
- A file ported from another project keeps a header naming the project, the version it
  was ported from, the original copyright line and its license. See
  `src/material3/theme/theme.h`.
- Every ported value carries its source as a comment: file and line at the pinned
  version, as `theme_data.dart:480`. A file name without another word means `material_ui`,
  below `lib/src/`; a value from the framework is written `flutter: <path>:<line>`, below
  `packages/flutter/lib/src/`.
- A value from another place of the Flutter repository, such as the engine, is written
  with the version and the path from the repository's root:
  `flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:347`. A value from Skia, which
  the engine draws with, names the file below Skia's root at the revision in
  `cmake/SourcePin.cmake`: `SkShadowUtils.cpp:493`. A file with many such references may
  say once, at its top, which files its short references mean
  (`src/material3/shadow/physicalshadow.h`).
- A value of a component from Material's Android library (decision 0025) is written as that
  record says, `mdc-android: <path>:<line>` below the library's root at the version in
  `cmake/SourcePin.cmake`. What the library inherits is written in the same way with the
  project's name and version: a value of AndroidX customview, at the version pinned there,
  `androidx customview 1.2.0: androidx/customview/widget/ViewDragHelper.java:<line>` below the
  root of its sources; a value of the Android framework, which is no pin, with the commit of
  frameworks/base it was read at, `android frameworks/base 1cdfff555f4a:
  core/java/android/view/ViewConfiguration.java:<line>`. A file with many such references says
  once, at its top, which files its short references mean
  (`src/material3/swipeablelistitem/swipemotion.h`).
- What an Expressive part takes from Material's library for Jetpack Compose (decision 0032)
  is written `compose material3: <file>:<line>`, the file below
  `commonMain/androidx/compose/material3/` of the sources jar pinned in
  `cmake/SourcePin.cmake` (`compose material3: Switch.kt:188`; a file of another source set
  with its path from the jar's root). What that library inherits from another Compose library
  is written with that library's name and its version, pinned there too: Compose Foundation
  at the version Compose Material 3 requires, `compose foundation 1.12.0:
  gestures/AnchoredDraggable.kt:1346`, below `commonMain/androidx/compose/foundation/` of its
  sources jar, Compose UI at the version Compose Material 3 requires, `compose ui 1.12.0:
  input/pointer/util/VelocityTracker.kt:274`, below `commonMain/androidx/compose/ui/` of its
  sources jar, Compose Animation at the version that Foundation requires, `compose
  animation 1.12.0: EnterExitTransition.kt:1376`, below
  `commonMain/androidx/compose/animation/` of its sources jar, and Compose Animation Core of
  the same release, `compose animation core 1.12.0: VectorizedAnimationSpec.kt:481`, below
  `commonMain/androidx/compose/animation/core/` of its sources jar. A file names the library and
  its version once in its header, with the copyright lines of the files it took from, and a
  file with many such references says once which files its short references mean
  (`src/material3/chip/chipmotion.h`). The numbers of a spring never come from there: they
  are those of `Springs`, the source's.
- What the shapes of Material 3 Expressive take from below the Material library is written
  with the project's name and its version, pinned in `cmake/SourcePin.cmake`: an operation of
  the package `vector_math`, `vector_math 2.4.4: lib/src/vector_math_64/matrix4.dart:923`,
  below the package's root, and the sort of a Dart list, `dart sdk 3.13.7:
  sdk/lib/internal/sort.dart:64`, below the root of the Dart SDK's repository. A file with
  many such references says once which files its short references mean
  (`src/material3/polygon/morph.cpp`).
- What the seed color of an image takes from the Dart package that the Material library computes
  colors with ([decision 0039](docs/decisions/0039-seed-color-of-an-image-ported-from-dart.md)) is
  written with its name and version, pinned there too, `material_color_utilities 0.13.0:
  lib/score/score.dart:70`, below the package's root, and the random numbers of the Dart SDK as the
  sort above (`src/material3/color/colorquantizer.cpp`).
- A code point of an icon font is written with the list of that font and its line, at the
  commit in `cmake/SourcePin.cmake`: `MaterialIcons-Regular.codepoints:1509`. The lists lie
  beside the fonts in `src/material3/icons/`.
- The project is listed in `THIRD_PARTY_NOTICES.md` with its full license text, and the
  derived files are listed there. Whoever brings a file of a new origin into the repo adds
  its section in the same change. A file derived from two projects is in both sections. The
  CTest entry `notices/files` finds what is missing (`tools/notices/check_notices.py`).
- Code of other projects that is used as it is lies in `third_party/<name>/`, with its
  license file and a note of the commit it was taken at.
- Moving the pin to a newer version is one change: `cmake/SourcePin.cmake`, every value
  and reference that moved, and the reference images.

## Tests

- Tests are written first: the test, its failure, then the code.
- The tests are run by CTest and found by their files; no list is edited.
  - `tests/auto/<part>/tst_<name>.cpp` is a Qt Test program of its own, linked to
    `Material3::Material3`: the CTest entry `<part>/<name>`.
  - `tests/auto/<part>/tst_<name>.qml` is a Qt Quick Test file, run by the one runner
    program `Material3QuickTests`, which selects the style `Material3` and no fallback
    style: the CTest entry `<part>/<name>.qml`.
- A C++ test includes the module's headers as `"<part>/<header>.h"`. A Qt Quick test file
  belongs to no QML module; it imports `Material3`.
- Run them with `ctest --test-dir build-macos --output-on-failure`; one of them with
  `-R theme/theme`.
- A test that needs the source is always added and skips itself
  ([decision 0012](docs/decisions/0012-sources-pinned-in-one-file.md)). There are four,
  and all read an unpacked `material_ui` named by the cache variable `MATERIAL3_SOURCE_DIR`
  (`-DMATERIAL3_SOURCE_DIR=<directory>`):
  - `tokens/source` (`tools/token_reference`) compares the token singletons with the
    source, `Springs` among them, and the geometry of the text theme's styles. When the variable is empty, its script exits with the
    code 77, which is the test's `SKIP_RETURN_CODE`.
  - `icons/table` (`src/material3/icons/part.cmake`) checks that the table of icon names
    is what `tools/icons/gen_icons.py` writes. When the variable is empty, the test
    prints a line that starts with `Skipped:`, which is its `SKIP_REGULAR_EXPRESSION`.
  - `animatedicon/data` (`src/material3/animatedicon/part.cmake`) checks that the data of the
    animated icons is what `tools/animated_icons/gen_animated_icons.py` writes, and skips as
    `icons/table` does.
  - `icons/drawings` (the same file as `icons/table`) measures every icon against the original's drawing
    and checks the lists in `tools/icons` (`tools/icons/check_drawings.py`). It also needs
    the icon font of the Flutter SDK, which is never copied into the repo: the environment
    variable `MATERIAL3_SOURCE_ICON_FONT` names the file when `ctest` runs. Without the
    font or without the Python package Pillow the script prints a line that starts with
    `Skipped:` and exits with the code 77.

  CTest marks them `***Skipped`, lists them under "The following tests did not run", and
  the run still succeeds.
- `icons/lists` (`tools/icons/check_lists.py`) needs nothing from outside: it checks that
  the table of icon names follows from the lists in `tools/icons` and that their numbers
  are the ones written down in the script. A number that changes with a new pin is
  reviewed and then changed there and in the decision record. `icons/symbols`
  (`tools/icons/gen_symbols.py --check`) needs nothing either: the table of the names of
  Material Symbols Rounded is what the script writes.
- Tests that look at pixels drawn by the graphics card need a real window: under
  `-platform offscreen` Qt Quick draws with its software renderer, which draws no
  `ShaderEffect` and antialiases shapes and text differently. No test fails there for that:
  a test skips what it cannot see. These skip as a whole offscreen and need a window:
  `menu/menushadow`, `outline/outline`, `snackbar/snackbarshadow`,
  `textfield/textfieldoutlinepixels` (device pixel ratio 3), `menu/menupixels.qml` and
  `segmentedbutton/segmentedbuttonpixels.qml`. With `icons/drawings`, which skips without the
  original's icon font wherever it runs (above), these are the seven tests that a run
  offscreen with the source and without that font shows as skipped. Others skip only their
  functions that read such pixels, with the same text and what is not drawn after it, and
  pass with the rest: `ink/statelayer`, `ink/statelayer.qml`, `shadow/elevationshadow`,
  `shadow/elevationshadow.qml` (shaders), `progress/progressanimation` (the edge of the arc
  drawn by Qt Quick Shapes), `icons/icon.qml` (the pixels of a mirrored glyph) and
  `textfield/textmagnifier.qml` (the lens). What they skip is tested in a window only.
  Seven tests read such pixels without a window and so run offscreen too:
  `checkbox/checkboxmarkpixels` and `chip/filterchipmarkpixels` (the check mark while it
  draws itself, device pixel ratio 3), `animatedicon/animatediconpixels` (its edges, and what
  it covers on its way), `circleavatar/circleavatarpixels` (an image cut to a circle, its edge
  and its fade), `carousel/carouselpixels` (the corners of its items),
  `carousel/carouselsharp` (the texts in them at the ratios 1.25, 1.5, 2.625 and 3) and
  `fabmenu/fabmenuitempixels` (an item of a
  `FloatingActionButtonMenu` while it fades: one picture, at its width to the fraction of a
  pixel) never show their window, which Qt Quick then draws
  into a texture with the graphics card, and choose the platform offscreen themselves
  (`tests/auto/checkbox/markpixels.h`). They skip as a whole only on a machine where no
  graphics card draws.
  A test that skips as a whole for want of such a window skips in its `initTestCase` with
  the text `needs a window that draws with the graphics card`, verbatim (`QSKIP` in C++,
  `skip` in QML), and CTest then shows it as skipped instead of passed
  (`tests/auto/CMakeLists.txt`). In QML a `skip` in `initTestCase` does not stop the test
  functions (Qt 6.11.3, `QtTest/TestCase.qml`): such a test also skips in `init()`, with
  the same text. Every other test also passes with `QT_QPA_PLATFORM=offscreen`. Tests
  with windows disturb each other when several run at once on one desktop (focus, the
  pointer): run one `ctest` at a time.
- Tests write the clipboard only offscreen. There the clipboard is the process's own (Qt's
  offscreen platform keeps the default clipboard in the process); in a window it is the
  system's, the user's. A test that writes it (a copy, a cut, `QClipboard::setText()`,
  `clear()`) first skips unless the platform is `offscreen`, with the reason in the message:
  `skipUnlessOwnClipboard()` (`Qt.platform.pluginName`) in the Qt Quick tests,
  `QGuiApplication::platformName()` and `QSKIP` in C++. A test that does other things first
  may skip only before its part that writes. As a safety net the runner `Material3QuickTests`
  and every C++ test program that writes the clipboard hold a `ClipboardKeeper`
  (`tests/shared/clipboardkeeper.h`), which saves every format of the clipboard when the
  program starts and puts it back at its end, after failed tests too; a clipboard it could
  not save faithfully it never writes. A crash leaves what the test wrote.
- A pixel test with a window does not depend on the screen its window lands on: the
  device pixel ratio changes what is drawn. It either runs every ratio it claims itself
  (`tests/auto/outline/tst_outline.cpp` starts itself once per ratio 1, 2 and 3 with
  `QT_SCALE_FACTOR` and checks the ratio its window got), or it checks the ratio it
  needs and fails with a message when the window has another one. A test that holds a
  press skips, and does not fail, when the application loses its activation meanwhile
  (`SKIP_IF_ACTIVATION_LOST` in `tests/auto/ink/steppedscene.h`, `skipIfActivationLost()`
  in the Qt Quick tests); such a skip is no pass, run the test again.
- A Qt Quick test reads the pixels of `grabImage()` only through `tests/auto/pixels.js`
  (`import "../pixels.js" as Pixels`; `Pixels.at(image, item, x, y)` at the item's logical
  coordinates, `Pixels.center(image)`). The image has the window's device pixels: as many
  as the logical size offscreen, twice as many in a window on a screen with the ratio 2,
  where `image.pixel(x, y)` at logical coordinates reads the wrong place. Run a test that
  reads pixels once in a window on such a screen, or with `QT_SCALE_FACTOR=2`.
- `enable_testing()` is called in the top-level `CMakeLists.txt`, before any directory
  adds a test. A part or a directory of tests that adds a test does not call it.
- Pixel tests of animations use `tests/auto/ink/steppedscene.h`: a scene in a window
  whose animations are stepped by an animation driver of the test program, so that "100 ms
  after the press" is that exactly on every machine. Such a test has the main function
  `steppedSceneMain()`.
- qmllint: `cmake --build build-macos --target all_qmllint` runs it over the module
  (`Material3_qmllint`), the gallery (`Material3GalleryQml_qmllint`) and the Qt Quick tests
  (`Material3QuickTests_qmllint`), and over the QML of the tools: the capture program of the
  image comparison and its scenes (`material3_capture_qmllint`,
  `material3_capture_scenes_qmllint`) and `tools/pipelines` (`material3_pipelines_qmllint`,
  `material3_pipelines_scene_qmllint`, `material3_pipelines_gallery_qmllint`). When all is
  well it prints the commands and, as lines that begin with `Info:`, the imports that a file
  does not use; a line that begins with `Warning:` is a finding.
- qmllint finds a module in a folder below the directory it is run in before the ones on its
  import paths (Qt 6.11.3). A lint target runs in its build directory, so a build folder that
  has kept a module's folder from an older layout there lints against that old module, with
  `missing-property` warnings for everything the module has gained since
  (`build-macos/tools/compare/capture/Material3Compare` beside the current
  `qml/Material3Compare`). Configuring again does not remove such a folder: delete it, or
  start with a new build folder.
- Looks ported from the source are tested by comparison with images of the original, with
  numbers, not by eye.
- Test code is not part of the shipped library.
- A part whose motion is ported from Material's library for Jetpack Compose gets its scenes
  in `tools/compose_reference` with the part: the trigger that starts the motion, played by
  the original and by the style with a stopped clock, and the original's track checked in
  ([decision 0033](docs/decisions/0033-compose-parts-against-the-running-original.md),
  [its README](tools/compose_reference/README.md)). A difference from the original that is
  deliberate is entered in the scene's `expectations.json` with its reason, never by a wider
  tolerance. The comparison is run by hand, as the image comparison is; `ctest` does not
  need it.
- A change is done when the tests and qmllint pass on the desktop and the gallery builds
  for iOS and starts in the simulator with the style in use.
- The port of a component is done only with its second level
  ([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)): its
  Expressive side is added with it, from the source where the source has it and otherwise
  from Material's library for Jetpack Compose, then with its scenes in
  `tools/compose_reference`
  ([decision 0033](docs/decisions/0033-compose-parts-against-the-running-original.md)), or
  "no difference" is recorded for it, with the reason. The record is the row of the
  component's part in the table "Material 3 Expressive coverage" of `docs/expressive.md`, whose
  status is `ported`, `no difference` or `open`. A row that says `open` names what is still
  to do and why; a port is not done by it. A part that is no component is named below that
  table instead. The CTest entry `expressive/coverage`
  (`tools/expressive_coverage/check_coverage.py`) fails when a directory below
  `src/material3/` is in neither place, when either names one that does not exist, or when
  a status is none of the three; `expressive/coverageselftest` checks that check with
  mistakes planted in copies of that file.

## Gallery

- A page is one file `examples/gallery/pages/<Name>Page.qml` with an `Item` as its root.
  The start page's list is generated from the files when CMake configures; the title is
  the file name without `Page`, with a space before each further capital letter.
- The gallery is plain ([decision 0007](docs/decisions/0007-plain-gallery.md)): this
  style without a fallback, neutral content, no command-line switches. What can be changed
  is a control on a page.
- A part that draws in a new way (a shader of its own, a layer, a shape, a blending) needs
  that way in `src/material3/warmup/ShaderWays.qml`. Run `material3_pipelines` once the part has
  its scenes and its page: it ends with 1 and names what `ShaderWarmup` does not draw
  ([its README](tools/pipelines/README.md)).
  It ends with 1 as well for a scene file that `tools/golden/reference/index.json` does not list
  and for an entry without a file, and with 2 for an `--only` that matches nothing.
- A new or changed page needs its counterpart in the counter gallery
  `tools/gallery_reference`, built from the original, in the same commit
  ([its README](tools/gallery_reference/README.md)). The CTest entry
  `gallery/pages` checks the page list and the pages' fixed texts. The page of a component
  that the original does not have gets none: it is listed as absent
  ([decision 0025](docs/decisions/0025-parts-the-source-lacks.md)), also one of a component
  from Compose Material 3
  ([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)), whose
  header comment names both records.

## Decisions

A decision that shapes the project (a naming or license question, a pattern for all
controls, a new source) gets a record in `docs/decisions/`; see its README for the format.

## Commits

- One topic per commit. The summary line is imperative, capitalized, at most 70
  characters, without a period: `Add the baseline color schemes`.
- The body says why the change is needed, wrapped at 72 columns.
- No personal data in the repo: no names, email addresses, team IDs, bundle IDs of real
  accounts or absolute home paths. Use `com.example.*` placeholders.

## License

Contributions are licensed under the BSD 3-Clause License (see `LICENSE`).
