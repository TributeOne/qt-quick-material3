# 0007. A plain gallery that uses this style

Status: accepted (2026-12-11)

## Context

A project of controls needs a place where each of them can be seen and tried. A styled
demo app with content of its own shows the result well, but is hard to read as an example
and says little about a single control. The related project qt-native-extras keeps a plain
gallery for that reason (its decision 0011); there the gallery uses Qt's default style,
because that project is not about looks.

## Decision

The gallery (`examples/gallery`) is as plain and regular as possible:

- It uses this project's style, `Material3`, and sets no fallback style. A control that
  is not ported yet is Qt's Basic one there, so that it stays visible what is missing.
- One file per page in `pages/`, one subject per page. The start page is a list generated
  from the files, so a new page is one new file and nothing else.
- The start page has the controls for what holds for the whole window: `Theme.brightness`
  and `Theme.platform`.
- Neutral placeholder content only, no demo data.
- No command-line switches. What can be changed is a control on a page.
- No test code. The automated tests are in `tests/auto`.
- At its start it logs one line with the style in use, the types of its window and the
  window's color.

## Consequences

- The gallery doubles as the reference for how an app uses the style.
- While controls are missing, the gallery looks mixed: Basic controls on a window that
  follows `Theme`. That is the state of the port made visible, not a defect of the
  gallery.
- The Basic controls read the palette, not `Theme`. The gallery's window binds its
  palette to roles of `Theme.colorScheme` (`examples/gallery/Main.qml`), so that they
  follow the brightness chosen on the start page and light and dark can be judged. They
  are still Basic controls. The style's `ApplicationWindow` sets no palette; an app that
  uses a fallback style decides that for itself.
- The gallery's own text is the style's `Label`, which has the theme's color for text and
  the window's font.
