# 0022. A tool from outside may show a menu of this style as a native menu

Status: accepted (2026-12-16)

Adds to [0010](0010-theme-propagation-and-popups.md) and
[0017](0017-popups-follow-their-parent.md), which stay in force: the popups of this style
are `Popup.Item`.

## Context

An app may want to offer its users the platform's own menus instead of the style's, on
the platforms that have them. Qt Quick Controls shows a `Menu` as a native menu when its
`popupType` is `Popup.Native` and the platform supports it (Qt 6.11.3: Android, iOS, macOS,
Windows, and Linux with the GTK+ platform theme); elsewhere it falls back to `Popup.Item`.
A tool outside this style can read the app's `Menu`, set its `popupType` before it opens
it, and set it back for the style's menu. The style's `Menu` sets `popupType: Popup.Item`
(0010); an assignment from outside replaces that value.

## Decision

- The style's popups stay `Popup.Item`. The style itself never chooses another type.
- A tool from outside may set `popupType` of a `Menu` of this style to `Popup.Native` (or
  `Popup.Window`) for one opening. The style does not prevent it, and does not take it
  back. The tool that sets it sets it back.
- No other popup of the style (`Dialog`, `BottomSheet`, `SnackBar`, `Tooltip`) is meant to
  be shown that way; their look and motion are the control.

## Consequences

What a menu loses when it is shown natively, by Qt's own rules (`qquickmenu.cpp`, "Limitations
when using native menus", Qt 6.11.3):

- The delegates are not drawn. Every entry is the platform's own row: the style's
  `MenuItem` with its state layer, ink, icon font, leading and trailing parts and its
  heights is replaced by text, an enabled state, a check mark and an icon where the platform
  shows one. Rows that an app draws in a menu itself are not shown at all. An app that
  offers native menus puts everything an entry says into its text.
- The surface of the style is not drawn: its color, corner radius, elevation and shadow,
  and the opening and closing motion. `Theme` has no effect on the menu; the platform's
  color scheme applies.
- Of the `Menu` API only a subset works: position, `visible`, `opened`, `title`, `count`,
  the content, `open()`, `popup()`, `close()` and their signals. Opening blocks on some
  platforms: `popup()` returns only after the menu has closed.
- The tests and the image comparison capture the window; a native menu is not in the
  picture and is not tested by this project.
- Added 2026-12-28: every separator of the menu is shown, and every entry, whatever its
  `visible` says, and an item that is neither a `MenuItem` nor a `MenuSeparator` is not (found
  by test with Qt 6.11.3, `tests/auto/menu/tst_menunative.cpp`). So a menu with `MenuGroup`s
  has a separator of its own between two groups that have entries and none elsewhere; the
  titles of the groups are not shown. With `Menu.grouped` false it has no separator of its
  own. Changed to true while a native menu is open, the separators are seen at its next
  opening, as any entry that is inserted meanwhile.
- A sub-menu follows its root menu: a native root menu shows its sub-menus natively.
