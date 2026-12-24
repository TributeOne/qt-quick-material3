# 0031. A part of the framework's widgets library may enter when a Material part of the source needs it

Status: accepted (2026-12-24)

Adds to [0001](0001-port-from-flutter-pinned.md) (the source and its pin) and
[0015](0015-extra-types-named-after-the-original.md) (extra types and their names).

## Context

0001 makes the project a port of Flutter's Material library, `material_ui`. Values that live
below it come from the Flutter framework at the version in `cmake/SourcePin.cmake`: curves,
the slops of the gestures, the painting of shadows. So far these were numbers and rules that a
Material component uses inside; no widget of the framework was a type of this module.

Material 3 has a standard bottom sheet: a surface at the bottom of a page that rests as a low
bar and is pulled up, beside the modal one that the module has as `BottomSheet`. The source
builds it from two layers:

- the Material shell: `Scaffold.bottomSheet` wraps what the app gives it in the bottom sheet's
  surface (`scaffold.dart:2529-2563`);
- the drag between sizes: `DraggableScrollableSheet`, a widget of the framework's widgets
  library (flutter: `widgets/draggable_scrollable_sheet.dart`), which the app puts into the
  shell. The Material library knows of it and is written for it: the scaffold listens to its
  notifications (`scaffold.dart:2561-2562`, `3625-3626`) and resets it on "back"
  (`scaffold.dart:2534`), the bottom sheet closes when such a sheet reaches its smallest size
  and asks for that (`bottom_sheet.dart:354-360`, `425-426`), and the bottom sheet's own drag
  stands back for the one inside: it takes a drag only once the drag has passed its threshold
  (`onlyAcceptDragOnThreshold`, `bottom_sheet.dart:1578`; flutter:
  `gestures/monodrag.dart:742`).

Without the second layer the standard bottom sheet has one size. There were three ways to go
on:

- Leave the drag to each app. Then the component the specification describes, a sheet that is
  pulled up, is not in the module, and every app writes its own sizes, snapping and release.
- Write a drag of this project's own into the shell. That is a design, which 0001 rules out,
  with nothing to measure it against.
- Port the widget the source uses.

## Decision

- A part of the Flutter framework's widgets library may enter the module when a Material part
  of the source needs it for a component of Material 3. The first one is
  `DraggableScrollableSheet`, for the standard bottom sheet's drag between sizes. The need is
  shown in the source and named in the part's file: where the Material library uses the widget
  or is written for it.
- It is no door to the widgets library as such. A widget that no Material component of the
  source needs does not enter, however useful it is, and Qt's own types stay what an app uses
  wherever they do the same (`Flickable`, `ListView`, the layouts).
- Such a part is ported as the Material library is (0001): from the framework at the version
  pinned in `cmake/SourcePin.cmake`, behavior and numbers from its source, each with file and
  line, tests first, and what is left out listed in the file's head.
- It is an extra type named after the original's widget (0015), with the widget's constructor
  arguments as its properties, in a part of its own (`src/material3/draggablescrollablesheet`).
  "Flutter" appears in no name.
- Its source references name the framework explicitly, as every reference to the framework
  does: `flutter: widgets/draggable_scrollable_sheet.dart:306`, below
  `packages/flutter/lib/src/`. A file whose references are mostly to one file of the framework
  may say so once at its top and write the lines alone.
- The header of such a file names the framework, the version, its copyright line and its
  license, as the files do that already carry values of the framework.

## Consequences

- The module has a type that is no Material component by itself: `DraggableScrollableSheet`
  draws nothing. The README lists it with what it is for.
- No new pin and no new license: the framework is pinned already
  (`MATERIAL3_PIN_FLUTTER_VERSION`), and `THIRD_PARTY_NOTICES.md` already lists it, with the
  copyright line "Copyright 2014 The Flutter Authors" under the terms of `material_ui`. The
  new files are added to the list of derived files there, marked as coming from the framework.
- The image comparison and the counter gallery can build such a widget from the original, as
  they build Material components: they are Flutter programs. Whether a widget of this kind
  gets scenes is decided with the component that needs it; one that draws nothing is measured
  through that component.
- A widget of the framework is written for the framework's own machinery (its scroll
  positions, its gesture arena, its notifications). What of that has no counterpart in Qt Quick
  is left out and listed as a known deviation in the file, as for every part; the first one
  leaves out the handover between the sheet and a list that scrolls inside it.
- Moving the pin of the framework moves these parts with it, as it moves every value of the
  framework.
