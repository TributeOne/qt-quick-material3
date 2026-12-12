# 0018. The library carries the original's English texts, marked for translation

Status: accepted (2026-12-12)

## Context

Until the app bar, the library had no text of its own: the parts that would have needed
one (the tooltip and the name of a popup menu button, the name of a snack bar's close
icon, the names of a dialog's and a menu's barrier) left it out, and each said so in its
header. The back and close buttons of the app bar are icons without a label. Without a
name, assistive technology announces them as an unnamed button.

The source gives them a name from its localizations: `MaterialLocalizations`, whose
English default is "Back" and "Close" (`material_localizations.dart:1077, 1083` in
`material_ui` 1.13.0), used as the tooltip and the semantic label of the button
(`action_buttons.dart:200-202`). An app of the source translates through its own
localizations delegate.

The options were: leave the names out and let every app set `Accessible.name` itself, or
carry the source's English texts and let the app translate them.

## Decision

- A part that needs a text the source takes from its localizations carries the source's
  English default, marked with `qsTr()` in the QML file of the part, and names the line of
  `material_localizations.dart` it comes from.
- The library ships no translations. An app that is not in English translates the texts
  with Qt's translation tools, like its own: the context of a text is the QML type of the
  part (`BackButton`, `CloseButton`).
- The first texts are the names of `BackButton` ("Back") and `CloseButton` ("Close").

## Consequences

- An app gets named back and close buttons without doing anything; it still overrides a
  name with `text` or `Accessible.name`.
- An app's translation run has to include the texts of the library (the style's QML files)
  to translate them.
- The texts that earlier parts left out (popup menu button, snack bar, dialog and menu
  barriers) can now be added the same way when an app needs them; until then their
  headers say they are not ported.
