# 0010. Theme is inherited through the item tree; popups follow their window and are items of it

Status: accepted (2026-12-11)

## Context

What an app chooses (brightness, platform, font family, seed color) has to reach every
control below the place where it is set. Qt Quick Controls has a class for attached types
that do this, `QQuickAttachedPropertyPropagator`, which Qt's own styles use.

A popup is not below the item that declares it: Qt Quick Controls puts an open popup
into the overlay of its window, or, since Qt 6.8, into a window of its own
(`Popup.popupType`: `Popup.Item`, `Popup.Window`, `Popup.Native`).

## Decision

- `Theme` derives from `QQuickAttachedPropertyPropagator`. A value set on an item or a
  window holds for it and everything below it; assigning `undefined` makes a property
  follow the parent again.
- A popup follows its window, from the moment it opens, not the item that declares it,
  as with the attached types of Qt's own styles. A popup that is to differ sets `Theme`
  on itself.
- Popups of this style are `Popup.Item`: items in the overlay of their window, not
  `Popup.Window` and not `Popup.Native`.
  - The image comparison and the tests capture the window; a popup in a window of its own
    would not be in the picture.
  - It is what the original does: its menus, dialogs and snack bars are drawn in the
    overlay of the app's own view.

## Consequences

- A control of the style that has a popup sets `popupType: Popup.Item` on it.
- A popup cannot leave the area of its window.
- A control whose popup belongs to it (a combo box) and should follow the control, not
  the window, hands its values on to the popup itself.
