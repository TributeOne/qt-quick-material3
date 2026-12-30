# 0015. Components are extra types named after the original's widgets, on Qt's templates; their parts are properties

Status: accepted (2026-12-11)

## Context

[Decision 0003](0003-controls-style-on-templates.md) makes the project a Qt Quick Controls
style plus extra types. With the first components the question became concrete: which
component is a control of the style, and which an extra type?

Many of the original's widgets have no counterpart of the same shape among Qt's controls.
The original has four kinds of buttons and no one "button"; its list tile has a title, a
subtitle and an item on each side where Qt's `ItemDelegate` has a text and an icon; its
progress indicators are a linear and a circular one, both with and without a value, where
Qt has `ProgressBar` and `BusyIndicator`.

The image comparison (`tools/compare`) measures the parts of a component one by one: the
container, the line of the label, the icon. The scenes need to reach these items. The
first rule was "`background` and `contentItem` are the measurable parts". It does not
hold: a control resizes its `contentItem` to the whole area inside its paddings, while
the original keeps a label at its own size and centers it in what the minimum size
leaves over (`button_style_button.dart:563-573`). Measured with Qt 6.11.3: the content
item of a button of 64 x 48 with paddings of 12 was 40 x 24, the line of its label
34.6 x 20.

## Decision

- A component is a **control of the style** (a file named like the type in
  `QtQuick.Templates`) only where the original's widget and Qt's control are the same
  thing under the same name: `TextField`, `Switch`, `CheckBox` (the original's
  `Checkbox`), `RadioButton` (its `Radio`), `Menu`, `MenuItem`,
  `MenuSeparator`, `MenuBar`, `MenuBarItem` (its `SubmenuButton` in a `MenuBar`), `Dialog`,
  `DialogButtonBox`. Its `MenuItemButton`, `CheckboxMenuButton`, `RadioMenuButton` and
  `SubmenuButton` are the `MenuItem` of a menu in a `MenuBar` or a `MenuAnchor`.
- Every other component is an **extra type named like the original's widget**
  (`TextButton`, `FilledButton`, `OutlinedButton`, `ElevatedButton`, `IconButton`,
  `FloatingActionButton`, `ListTile`,
  `SwitchListTile`, `CheckboxListTile`, `RadioListTile`,
  `ReorderableListView` (with `ReorderableDragStartListener` and
  `ReorderableDelayedDragStartListener`), `ExpansionTile`,
  `ExpansionPanelList`, `ExpansionPanel`,
  `Stepper` (with `Step`, a description of a step), `CalendarDatePicker`, `YearPicker`,
  `DatePickerDialog`, `InputDatePickerFormField`,
  `TimePicker`,
  `DataTable` (with `DataColumn`, `DataRow` and `DataCell`), `PaginatedDataTable`,
  `Card`, `Divider`, `VerticalDivider`,
  `LinearProgressIndicator`, `CircularProgressIndicator`, `AlertDialog`, `SimpleDialog`,
  `SimpleDialogOption`, `BottomSheet`,
  `PopupMenuButton`, `MenuAnchor`, `SnackBar`,
  `SnackBarMessenger` (the snack bars of the original's `ScaffoldMessenger`), `MaterialBanner`, `SegmentedButton`, `Chip`, `ActionChip`, `ChoiceChip`, `FilterChip`, `InputChip`, `AppBar`, `SliverAppBar`, `FlexibleSpaceBar`, `BackButton`,
  `CloseButton`, `BottomAppBar`, `Tooltip`, `Wrap`, `RefreshIndicator`, `TabBarView`,
  `SearchAnchor`, `SelectableText`, `Autocomplete`, `Badge`, `CircleAvatar`,
  `CarouselView`; `MultilineTextField` is the original's `TextField`
  with more than one line, for which Qt has another template), built on the template that gives it behavior, keyboard handling and
  accessibility (`T.Button`, `T.ItemDelegate`, `T.SwitchDelegate`, `T.CheckDelegate`,
  `T.RadioDelegate`, `T.ProgressBar`, `T.Dialog`, `T.Popup`, `T.ToolBar`, `T.Pane`, `T.TextArea`,
  `T.Control` for a row of buttons), or on `Item` where there is no behavior.
- Properties: what the template already has keeps Qt's name and is not doubled
  (`clicked()` for `onPressed`, `enabled`, `text`, `icon.name`, `checkable` and `checked`
  for `isSelected`, `indeterminate` for a progress value of null, `placeholderText` for
  `hintText`, the four paddings). Everything else has the original's name, meaning and
  default. A named constructor becomes a property (`FilledButton.tonal` is `tonal: true`,
  the kinds of `IconButton` are `variant`). A widget argument that is an icon in practice
  is the icon's name, one that is text is a string, a free slot is an `Item`.
- A control of the style may have properties of its own (`TextField.labelText`). A file
  that sets one imports `Material3`: with `import QtQuick.Controls` alone it loads, but
  qmllint reports the property as missing.
- The **parts** of a component are read-only properties of the type `Item`, named
  `<part>Item` after the part names of the reference (`labelItem`, `iconItem`,
  `titleItem`, `indicatorItem`, ...); a part that does not exist at the moment is null.
  `background` is the container, and the control itself is the tap target. `contentItem`
  is not a part. Parts are not found by `objectName`: a property is typed, documented in
  the file and checked by qmllint, and `objectName` belongs to the app.
- Not ported for now: the original's style objects (`ButtonStyle`), its theme data
  classes, its states controllers. Single overrides are properties under the names of
  the original (`foregroundColor`, `overlayColor`, ...).

## Consequences

- An app writes `FilledButton { text: ...; onClicked: ... }`: the original's name with
  Qt's way of using a button. The source can be read side by side with the port.
- Qt's `Button`, `ProgressBar` and `BusyIndicator` are not controls of the style. An app
  that writes them gets its fallback style. `Button` is not added: an app writes one of
  the five buttons instead (`flat` is a `TextButton`, `highlighted` a `FilledButton`).
  `ItemDelegate` is a control of the style: the row of a one-line `ListTile`.
- The part properties are a promise to users of the style, as any property is. They are
  described in each file as being there for measuring and testing.
- Controls that size their content themselves carry a helper as `contentItem` which
  centers the label and the icon; the paddings stay the original's and can be set as in
  every Qt style.
