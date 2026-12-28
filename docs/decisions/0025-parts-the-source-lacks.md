# 0025. A part the source lacks comes from Material's Android library or its specification, with its origin named

Status: accepted (2026-12-19); superseded for Material 3 Expressive by
[0032](0032-material-3-expressive-as-a-second-level.md)

Adds to [0001](0001-port-from-flutter-pinned.md) and
[0015](0015-extra-types-named-after-the-original.md). Both stay in force for every part the
source has.

## Context

0001 makes the project a port of Flutter's Material library: a look is answered by the source
at the pinned version, not by the specification and not by taste, and the port is measured
against images of the original.

Material 3 has components that library does not have. Two of them are needed now:

- List items that reveal buttons when they are swiped sideways. The specification describes
  them in a few sentences and marks them as available on Android only. Flutter's nearest
  widget, `Dismissible`, removes an item and reveals nothing that can be pressed.
- Side sheets, standard and modal. The specification lists them for Flutter as unavailable.
  Flutter's nearest widget is a `Drawer` at the end side, which is a navigation drawer with
  other measures.

There were three ways to go on:

- Leave such components to each app. Then every app designs them by itself, and the reason
  for this project, one measured Material 3 for Qt Quick, ends where Flutter's library ends.
- Design them here after the specification. That is what 0001 rules out, for the reasons it
  gives: the specification leaves much open, and nothing can be measured.
- Port them from another implementation by the specification's authors where one exists, and
  take the specification's own numbers only where none does.

Material's library for Android views (material-components-android, Apache License 2.0) is such
an implementation. It has the swipeable list item since 1.14.0, with its thresholds, its
motion and its sizes in the source. It has side sheets too (`sidesheet/`: the standard one,
the one beside which the content shrinks, and the modal one), with their width, colors,
shapes, scrim and motion; it leaves the layout inside the sheet to the app, and for that the
specification's measurements are the only numbers there are.

## Decision

- A component of Material 3 that `material_ui` does not have may enter from one of two further
  origins, in this order:
  1. **Material's Android library**, material-components-android, at the version pinned in
     `cmake/SourcePin.cmake`. It is ported as Flutter's library is: behavior, thresholds,
     motion and sizes come from its source, each with file and line.
  2. **The Material 3 specification** (m3.material.io), for a component neither library has
     and for what the Android library leaves to its apps (the layout inside a side sheet).
     Only what the specification states as a token or a measurement is taken from it. What it
     leaves open is taken from the nearest part of the pinned source and named as that
     (`drawer.dart:65`), never chosen by eye. What none of them gives is not built.
- A component that `material_ui` has is never taken from these origins, not in part either:
  0001 holds, and a value of the Android library or the specification does not replace a
  value of the source.
- **Names.** Such a component is an extra type named after its origin: the class of the
  Android library (`SwipeableListItem`), or the component's name in the specification where
  the library has no class of the component itself but a behavior or a dialog for it
  (`SideSheet`, the library's `SideSheetBehavior` and `SideSheetDialog`). The rest of 0015 holds: built on the Qt template that gives the behavior,
  Qt's names for what the template has, parts as `<part>Item` properties. A file named like a
  type of `QtQuick.Templates` is not used for it: that would style a control of Qt that has
  no counterpart in any of the origins.

  Corrected 2026-12-27: where the origin's class has the name of a type of Qt Quick Controls
  that is another thing, the component takes that name with `Material` before it. So far
  that is the button group of Compose Material 3, `ButtonGroup`
  ([0032](0032-material-3-expressive-as-a-second-level.md)), which is `MaterialButtonGroup`:
  Qt's `ButtonGroup` is the group of buttons of which one is checked, which apps of the style
  use with its radio buttons. A type of the module named like it would take its place in
  every file that imports both, and a file of the style named like a type of
  `QtQuick.Templates` is what the sentence above rules out. The attached type of the group's
  children is `ButtonGroupItem`, as the origin calls a child of its group
  (`ButtonGroup.kt:1061`) and as `TabPage` is the attached type of the pages of a
  `TabBarView`.

  Added 2026-12-28: a part of a component that stands for a control of Qt is named like that
  control's parts. The group of entries of Compose's menu, `DropdownMenuGroup`, is `MenuGroup`:
  the style's `Menu` and `MenuItem` are its `DropdownMenu` and `DropdownMenuItem`, and Qt Quick
  Controls has no type of the name.
- **Source references.**
  - A value of the Android library is written with the library's short name and the path
    below its root: `mdc-android: lib/java/com/google/android/material/listitem/ListItemLayout.java:212`,
    a resource as `mdc-android: lib/java/com/google/android/material/listitem/res/values/dimens.xml:20`.
    A file with many such references may say once, at its top, which directory its short
    references mean.
  - A value of the specification is written with the page and the token or the heading it
    stands under, and the day it was read, once per file:
    `m3.material.io/components/side-sheets/specs, "Measurements" (read 2026-12-19)`. The
    specification has no versions; the day stands in the place of one.
  - The header of such a file names its origin, the version or the day, the copyright line
    where there is one, and the license.
- **Checks.** The image comparison and the counter gallery are built from Flutter's library
  and cannot draw these components.
  - Such a component is tested against the values of its origin: sizes, colors and shapes by
    measuring the items and their pixels, motion in stepped time (`steppedscene.h`), behavior
    by its thresholds. Every tested value is one the code carries a reference for.
  - It has no scenes in `tools/golden` and `tools/compare`.
  - Its gallery page has no counterpart in `tools/gallery_reference`. The counter gallery
    lists the page as one the original does not have and shows a placeholder for it; the
    check `gallery/pages` compares its title and its place and nothing else.
  - The README lists these components apart from the ported ones, each with its origin.
- **Drag thresholds.** Where a part's drag has to agree with the style's other drags and
  with the scroller around it, its touch slop may be the style's own (18 logical pixels for a
  finger or a pen, 1 for a mouse, from the framework's `gestures/constants.dart`) instead of
  the origin's. The part says so at the line and in the README's known differences, and keeps
  the origin's number where nothing around it competes (the swipeable list item's mouse slop
  is the origin's 8).
- **Notices.** The Android library gets its section in `THIRD_PARTY_NOTICES.md`, with the full
  text of the Apache License 2.0 and the list of the derived files, in the change that brings
  the first of them. The specification's text and pictures are not copied; its numbers are
  facts and are cited.
- **Side sheets enter before an app uses them.** The rule that nothing enters in advance
  stays. Side sheets are the exception this record makes: they are built now, standard and
  modal, because the app this project is built for needs them soon and the pattern for such
  components is settled with them.

## Consequences

- The project is no longer a port of one library only. Which origin a component has is
  written in its file's header, in the README and in the notices, so a reader never has to
  guess what a value was measured against.
- For these components there is no picture of an original to compare with. A wrong reading
  of the origin shows only in the tests against its numbers and in use; the README says so
  where it lists them.
- A second pinned source has to be moved deliberately, as the first: the pin, every value
  that changed and their tests together.
- The Android library's values are in Android's units. A `dp` is a logical pixel here, as
  Flutter's logical pixel is; a velocity that the library does not scale by the screen's
  density, in device pixels a second, is taken at the density of the device the port was
  compared with (the swipeable list item: an emulator at density 3.0, so its threshold of 500
  is 500 / 3 logical pixels a second), and the file says so where it stands.

  Corrected 2026-12-20: this bullet said such a velocity is taken as its number in logical
  pixels a second; the original's value is device pixels a second on its 480 dpi (density 3.0)
  reference, so the port divides it by 3.0.
- When `material_ui` gets one of these components, the port from it replaces the part, by a
  new record.
- Material 3 Expressive stays outside, whatever the origin.
