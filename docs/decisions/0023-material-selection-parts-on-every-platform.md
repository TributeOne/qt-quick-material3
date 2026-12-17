# 0023. The selection parts of text are the Material ones on every platform

Status: accepted (2026-12-16); superseded for iOS and macOS by
[0024](0024-cupertino-selection-parts-on-ios-and-macos.md)

## Context

A text field, a multi-line text field and a selectable text of the source show their own
parts for a selection: handles, a toolbar with the actions, a magnifier, and with a mouse a
context menu. Which family the source draws depends on the platform
(`text_field.dart:1618-1702`, `selectable_text.dart:706-745` in `material_ui` 1.13.0):

- Android: the Material handles, toolbar and magnifier
  (`materialTextSelectionHandleControls`).
- Fuchsia: the Material handles (`materialTextSelectionHandleControls`), with the Material
  desktop menu as its toolbar (`adaptive_text_selection_toolbar.dart:329-332`), and no magnifier
  (`magnifier.dart:47-57`; framework `widgets/text_selection.dart:2237-2247`).
- Linux and Windows: the Material desktop menu, for a pointer and for a touch, and no handles
  (`desktopTextSelectionHandleControls`).
- iOS: the parts of the iOS look (`cupertinoTextSelectionHandleControls`), from the
  framework's Cupertino library.
- macOS: the context menu of the macOS look (`cupertinoDesktopTextSelectionHandleControls`).

This style ports the Material library (0001). The parts of the iOS and macOS looks belong to
the framework's Cupertino library, which is not part of that port; where an app wants the look of the
platform, the platform's own selection parts are there (`Theme.selectionControls:
Theme.PlatformControls`, the default).

## Decision

- When the style draws the selection parts (`Theme.selectionControls:
  Theme.StyleControls`), it draws the Material ones on every platform: on Android and iOS
  the Material handles, toolbar and magnifier; on Fuchsia the Material handles
  with the Material desktop menu; on Linux, macOS and Windows the Material desktop menu, for a
  pointer and for a touch, without handles.
- The parts of the iOS and macOS looks are not ported.
- The choice of the family goes by `Theme.platform`, like everything else that differs by
  platform; only the iOS and macOS branches of the source are replaced by the Material
  ones of the touch and the pointer platforms.
- The style replaces only the drawn parts (handles, toolbar, magnifier, menu); the gestures
  keep the platform's behaviour, as in the original (tap, long press and the crossing of
  handles go by `Theme.platform`).

## Consequences

- On iOS and macOS the style deviates from the source where it draws the selection parts.
  The image comparison of these parts runs against the source with its platform set to
  Android (touch) or Linux (pointer).
- An app that wants the look of iOS or macOS for a selection keeps
  `Theme.PlatformControls`: the platform draws its own parts there.
