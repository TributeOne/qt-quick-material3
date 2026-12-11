# 0017. A popup takes its theme from its parent item, before and after it opens

Status: accepted (2026-12-11)

Supersedes [0010](0010-theme-propagation-and-popups.md). Its other rules stay as they
were: `Theme` derives from `QQuickAttachedPropertyPropagator`, and the popups of this style
are `Popup.Item`, for the reasons given there.

## Context

`Theme` is inherited through Qt Quick Controls' `QQuickAttachedPropertyPropagator`, which
finds the attached parent of each attached object (0010). For a popup it takes the
attached object of the window of the popup's item
(`qquickattachedpropertypropagator.cpp:177-196` in qtdeclarative 6.11.3). That window
exists only once the popup is open; before, the propagator falls back to an object of the
QML engine, whose values are the defaults: the system's color mode. An item in a popup
takes the popup's attached object (`:150-163`), but only one that exists already: an item
whose `Theme` is made before the popup's has none until the popup opens, and then the
window's.

Two consequences were found:

- The entries of a menu had the system's theme until the menu opened and then jumped to
  the window's, and every `Behavior on color` in them animated that jump.
- A dialog declared inside an item that sets `Theme.brightness: Theme.Light` in a dark
  window was dark.

The source draws a menu and a dialog with the theme of the place they are shown from: it
captures the inherited themes of the calling context and wraps the route in them
(`InheritedTheme.capture`, `popup_menu.dart:1235`, `dialog.dart:1627` in `material_ui`
1.13.0).

## Decision

- A `Theme` attached to a popup takes the values not set on it from the `Theme` of the
  popup's parent item (the QML property `Popup.parent`), before and after the popup
  opens, and follows a change of `parent`.
- With `parent` null or the window's overlay (`parent: Overlay.overlay`, the common way
  to center a popup in its window) the popup follows the window.
- A popup in a window of its own (`Popup.Window`, `Popup.Native`) follows its parent
  item too.
- Values set on the popup's own `Theme` win, as everywhere.
- The `Theme` of a popup is made before the `Theme` of an item in it, so that the item
  finds it from the start.
- No private API of Qt: popups and the overlay are recognized by their class names
  (`QObject::inherits("QQuickPopup")`, `"QQuickOverlay"`), `parent` is read and followed
  through the meta-object. The popup listens to the change signals of the `Theme` it
  follows, since that `Theme` is not its attached parent.

## Consequences

- What a popup shows has the theme of the place it is declared from its first frame; an
  animated color has nothing to animate when the popup opens.
- A control whose popup belongs to it (a combo box) gets the control's theme in its popup
  without handing it on, since the popup's parent is the control.
- The class names are a weakness: were they renamed in Qt, popups would silently follow
  their window again. `tests/auto/theme/tst_popuptheme.qml` asserts that a popup below a
  light item in a dark window is light, and fails then.
- Qt's propagator looks for the attached objects of an item's ancestors without creating
  them. `Theme` therefore creates the popup's own `Theme` when an item inside the popup
  gets one first (`ensurePopupTheme()` in `src/material3/theme/theme.cpp`). An item that is
  moved into a popup later, while the popup has no `Theme` yet, keeps the defaults until
  the popup opens, and then follows the window instead of the popup's parent.
- Changes of the theme are not cross-faded as a whole. The source's app animates a new
  theme with `AnimatedTheme`, over 200 ms, linearly (`app.dart:999-1005`, defaults at
  `app.dart:214-215`); that is not ported. Controls that animate their colors animate a
  change of the theme by themselves.
