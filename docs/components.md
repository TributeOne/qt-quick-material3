# Components and controls

What the project has, as the table of its state, then the components one by one, the controls
that are not ported yet and the components from another origin.

| Part | State |
|---|---|
| The style `Material3`, selected at run time | Works on macOS and, with a static Qt, in the iOS Simulator |
| Controls of the style | `ApplicationWindow`, `Page` (with the color of the theme's surface), `Label`, `TextField`, `Dialog`, `DialogButtonBox`, `Menu`, `MenuItem`, `MenuSeparator`, `MenuBar`, `MenuBarItem`, `ItemDelegate` (the row of a one-line `ListTile`), `CheckBox`, `RadioButton`, `Switch`, `Slider`, `RangeSlider`, `TabBar`, `TabButton`, `ScrollBar`, `ScrollIndicator`, `Drawer`. Every other control is Qt's until it is ported; see [Controls that are not ported yet](#controls-that-are-not-ported-yet) |
| Components | `TextButton`, `FilledButton`, `OutlinedButton`, `ElevatedButton`, `IconButton`, `FloatingActionButton`, `ListTile`, `SwitchListTile`, `CheckboxListTile`, `RadioListTile`, `ReorderableListView`, `ReorderableDragStartListener`, `ReorderableDelayedDragStartListener`, `ExpansionTile`, `ExpansionPanelList`, `ExpansionPanel`, `Stepper`, `Step`, `CalendarDatePicker`, `YearPicker`, `DatePickerDialog`, `InputDatePickerFormField`, `TimePicker`, `DataTable`, `DataColumn`, `DataRow`, `DataCell`, `PaginatedDataTable`, `Card`, `Badge`, `CircleAvatar`, `CarouselView`, `Divider`, `VerticalDivider`, `LinearProgressIndicator`, `CircularProgressIndicator`, `AlertDialog`, `SimpleDialog`, `SimpleDialogOption`, `BottomSheet`, `StandardBottomSheet`, `DraggableScrollableSheet`, `PopupMenuButton`, `MenuAnchor`, `SnackBar`, `SnackBarMessenger`, `MaterialBanner`, `SegmentedButton`, `Chip`, `ActionChip`, `ChoiceChip`, `FilterChip`, `InputChip`, `AppBar`, `SliverAppBar`, `FlexibleSpaceBar`, `BackButton`, `CloseButton`, `BottomAppBar`, `NavigationBar`, `NavigationDestination`, `NavigationRail`, `NavigationRailDestination`, `NavigationDrawer`, `NavigationDrawerDestination`, `Tooltip`, `MultilineTextField`, `SelectableText`, `Wrap`, `RefreshIndicator`, `TabBarView`, `SearchBar`, `Autocomplete`, `DropdownMenu`, `DropdownMenuEntry`, `SearchAnchor`, `LoadingIndicator`, `MaterialShape`, `AnimatedIcon`: extra types named like the original's widgets, see [Components](#components) |
| `Theme` (attached type) | `brightness`, `platform`, `fontFamily`, `colorSchemeSeed`, `colorSchemeVariant`, `colorSchemeOverrides`, `styleVariant`, `motionScheme`, inherited down the item tree, and what follows from them: `dark`, `colorScheme`, `textTheme`, `visualDensity`, `tapTargetSize`, `minInteractiveDimension` |
| Colors | `Theme.colorScheme`: the baseline schemes, light and dark, or a scheme computed from `Theme.colorSchemeSeed` in one of nine ways (`Theme.colorSchemeVariant`), with single roles set by `Theme.colorSchemeOverrides`. `ImageSeed` finds the seed of an image. `ElevationOverlay.applySurfaceTint()` |
| Text | `Theme.textTheme` with the fifteen styles of the type scale and their emphasized variants, `TextLeading` for the place of the glyphs in their lines |
| Tokens (singletons) | `Durations`, `Easings`, `Springs`, `Shapes`, `Elevations`, `StateLayers` |
| Material 3 Expressive | The switch `Theme.styleVariant`, `Theme.motionScheme` and the springs (`Springs`). `TextButton`, `FilledButton` (also `tonal`), `OutlinedButton`, `ElevatedButton`, `IconButton` (its four kinds) and `FloatingActionButton` (its four types) have their Expressive form, ported from the original: see [Components](#components). `LoadingIndicator` and the shapes of that level (`MaterialShapes`, drawn by `MaterialShape`) are ported from the original too, which has them without a variant: they are the same in both levels. `Switch` and `SwitchListTile`, `FilterChip`, `ChoiceChip` and `InputChip`, `NavigationBar`, `NavigationRail`, `Drawer`, the modal `BottomSheet`, `CheckBox`, `RadioButton` (and their list tiles), `TabBar`, `Menu`, `SnackBar`, `Tooltip`, `TextField` with `MultilineTextField`, the hint of `SearchBar`, the segments of `SegmentedButton` and the text colors of `ListTile` move by the springs of the motion scheme, as Material's library for Jetpack Compose assigns them: see "Motion by springs with Material 3 Expressive" in [Material 3 Expressive](expressive.md), which also says what has no difference between the levels and what is not ported. The answer for every part of the module is in the table [Material 3 Expressive coverage](expressive.md#material-3-expressive-coverage). Every other component has no Expressive form of its own yet; the buttons it holds follow the theme, the icon buttons among them (see "Every `IconButton` follows the theme" under [Components](#components)), and the rest of it is drawn and moved as with `Theme.Material3` |
| Components from another origin | `SwipeableListItem` with `ListItemRevealLayout`, and `SideSheet`, from Material's Android library; `MenuGroup`, a group of entries of a `Menu`, `MaterialButtonGroup` with the attached type `ButtonGroupItem`, `SplitButton`, `LinearWavyProgressIndicator` and `CircularWavyProgressIndicator`, `FloatingActionButtonMenu` with `FloatingActionButtonMenuItem` and `ToggleFloatingActionButton`, and `HorizontalFloatingToolbar` and `VerticalFloatingToolbar` with `FloatingToolbarFloatingActionButton` and `FloatingToolbarVerticalNestedScroll`, and `FlexibleBottomAppBar`, components of Material 3 Expressive, from Compose Material 3: see [Components from another origin](#components-from-another-origin) |
| Extra types | `Icon` (the Material Icons fonts, by name), `StateLayer` (hover, focus, press and the ripple), `HoverSensor` (hover of a mouse, never of a finger), `ElevationShadow`, `Outline`, `ViewInsets` (the part of the window the on-screen keyboard covers), `CaretReveal` (keeps the line of a text input in view), `Reveal`, `ShaderWarmup` (draws once in every way of the style with the first picture) |
| Gallery | One page per subject in `examples/gallery` |

### Components

The components are extra types of `import Material3`, named like the widgets of the
original and built on Qt's templates, so they behave like Qt's controls: `clicked()`,
`enabled`, `text`, `icon.name`, `checked`, focus and keyboard are Qt's. Every other
property has the original's name, meaning and default
([decision 0015](decisions/0015-extra-types-named-after-the-original.md)). Each file
documents its properties and names the lines of the source its values come from.

```qml
import QtQuick
import Material3

Column {
    FilledButton { text: qsTr("Save"); icon.name: "add"; onClicked: console.log("save") }
    FilledButton { text: qsTr("Later"); tonal: true }
    OutlinedButton { text: qsTr("Cancel") }
    ElevatedButton { text: qsTr("Preview") }
    TextButton { text: qsTr("Details") }
    IconButton {
        variant: IconButton.FilledTonal
        tooltip: qsTr("Bookmark")           // shown by the mouse or a long press; the name
        icon.name: "bookmark_border"
        selectedIcon: "bookmark"
        checkable: true
    }

    ListTile {
        width: 360
        title: qsTr("Title")
        subtitle: qsTr("Supporting text")
        leading: Icon { name: "person" }
        onClicked: console.log("tapped")
    }
    SwitchListTile { width: 360; title: qsTr("Notifications"); checked: true }
    CheckboxListTile { width: 360; title: qsTr("Downloads"); onToggled: console.log(checked) }
    RadioListTile {
        width: 360
        title: qsTr("High")
        checkable: false                     // the app's model chooses: a tap only asks
        autoExclusive: false
        checked: settings.quality === "high"
        onClicked: settings.askFor("high")
    }
    Divider { width: 360; indent: 16 }

    SegmentedButton {
        id: range
        selected: [0]                        // indices; the app owns the selection
        onSelectionChanged: selection => range.selected = selection
        ButtonSegment { label: qsTr("Day") }
        ButtonSegment { label: qsTr("Week") }
    }

    LinearProgressIndicator { width: 360; value: 0.4 }
    CircularProgressIndicator { indeterminate: true }
}
```

- A button is its tap target: where the theme pads tap targets (phones) it is at least
  48 high and wide, and its `background` is the smaller container. The colors of the
  original's `styleFrom` are properties (`foregroundColor`, `backgroundColor`, ...), and
  `OutlinedButton` also takes `sideColor`, the color of its outline in every state.
  `ElevatedButton` has a shadow: the elevation 1, 3 under a mouse and 0 while it is
  disabled. The shadow reaches out of the button, so an item that clips its children has to
  leave room for it. A button that is disabled keeps its fill for the 200 ms in which the
  shadow goes, as in the original, and has the translucent one after that.
  A label too long for its button wraps into lines and the button grows, as in the
  original; `elide: Text.ElideRight` on `TextButton`, `FilledButton`, `OutlinedButton` or
  `ElevatedButton`
  makes it one line ending in an ellipsis instead. Their icon stands before the label;
  `iconAlignment: TextButton.End` (`FilledButton.End`, `OutlinedButton.End`,
  `ElevatedButton.End`), the original's
  `IconAlignment.end`, puts it after the label, with the paddings unchanged.
- **TextButton, FilledButton, OutlinedButton, ElevatedButton with Material 3 Expressive:** under
  `Theme.styleVariant: Theme.Material3Expressive` the four have the original's Expressive
  defaults (origin: `material_ui`, `generated/text_button_defaults_m3e.g.dart`,
  `filled_button_defaults_m3e.g.dart`, `filled_tonal_button_defaults_m3e.g.dart`,
  `outlined_button_defaults_m3e.g.dart`, `elevated_button_defaults_m3e.g.dart`). With
  `Theme.Material3` none of the following has
  an effect, and the buttons are what they were.

  ```qml
  Column {
      Theme.styleVariant: Theme.Material3Expressive

      FilledButton { text: qsTr("Save"); sizeVariant: ButtonSizeVariant.Medium }
      OutlinedButton { text: qsTr("Cancel"); shapeVariant: ButtonShapeVariant.Square }
      FilledButton { text: qsTr("Bold"); tonal: true; checkable: true }
  }
  ```

  - `sizeVariant` is the original's `ButtonStyle.sizeVariant`: `ButtonSizeVariant.XSmall`,
    `Small` (the default), `Medium`, `Large` or `XLarge`. The container is at least 32, 40,
    56, 96 or 136 high and 64 wide; the padding at the left and the right is 12, 16, 24, 48
    or 64, the same with an icon, with none above and below; the icon is 20, 20, 24, 32 or
    40 and stands 4, 8, 8, 12 or 16 from the label; the label has the text style
    `labelLarge`, `labelLarge`, `titleMedium`, `headlineSmall` or `headlineLarge`. The
    paddings and the gap do not follow the text scale, as they do with Material 3.
  - `shapeVariant` is the original's `ButtonStyle.shapeVariant`: `ButtonShapeVariant.Round`
    (the default, a stadium) or `ButtonShapeVariant.Square` (a rounded rectangle with
    corners of 12, 12, 16, 28 or 28 by the size).
  - A pressed button is a rounded rectangle with corners of 8, 8, 12, 16 or 16. The
    container goes from one shape to the next over 200 ms, the outline and the shadow with
    it, as the original's `Material` does; the state layer has the new shape at once. An
    app that sets `radius` or single corners on a button's `background` keeps them: the
    shape of such a button does not follow its state. A `background` of the app's own
    replaces the container altogether.
  - `checkable` makes a `FilledButton`, an `OutlinedButton` or an `ElevatedButton` a toggle
    button, the
    original's `isSelected`, with `checked` as its value; a click selects it, as with every
    checkable button of Qt, where the original leaves that to the app. A toggle button has
    colors of its own, also while it is not selected, and the selected one has the shape
    the other shape variant has at rest. A `TextButton` has no such form, as in the
    original. Assistive technology is told of a button that is selected or not. With
    `Theme.Material3` a checkable button looks like a plain one and is what Qt Quick
    Controls makes of it, for assistive technology too, as before.
  - The density is the standard one and the tap target is padded on every platform,
    whatever `Theme.visualDensity` and `Theme.tapTargetSize` are: a button is at least 48
    high also on the desktop.
  - The colors: the disabled fill is `onSurface` at 10 %, and a disabled `TextButton` has
    it too; a `FilledButton` has no shadow under a mouse; an `ElevatedButton` has the
    elevation 1 there as at rest; an `OutlinedButton` has its label
    in `onSurfaceVariant` and its outline in `outlineVariant` in every state, 1, 1, 1, 2 or
    3 wide by the size. The properties for colors hold as with Material 3.
  - Which buttons inside other components follow the theme: the buttons of a
    `DialogButtonBox` and the action of a `SnackBar` do, as in the original. The segments of
    a `SegmentedButton` and the buttons of the toolbars of a text selection stay Material 3,
    as the original keeps them.
- **The toggle button of Material 3 Expressive** is a checkable `FilledButton` (also
  `tonal`), `OutlinedButton` or `ElevatedButton` under `Theme.Material3Expressive`, the
  original's `isSelected`
  (`button_style_button.dart:176`, `filled_button.dart:553-577`, `outlined_button.dart:478`,
  `elevated_button.dart:524`),
  and no component of its own. Compose Material 3 has it as one, `ToggleButton` with
  `ElevatedToggleButton`, `FilledTonalToggleButton` and `OutlinedToggleButton`
  (`ToggleButton.kt:157, 275, 362, 447`), but it is the same thing in Material's terms: it has
  no tokens and no shapes of its own, and reads the tokens that the original's Expressive
  defaults are generated from. The five heights 32, 40, 56, 96 and 136, the paddings, the icon
  sizes and the gaps are those of the buttons (`ToggleButton.kt:491-509, 556-665`;
  `tokens/ButtonXSmallTokens.kt` to `tokens/ButtonXLargeTokens.kt`); the shape is round at
  rest, 8, 8, 12, 16 and 16 while pressed and 12, 12, 16, 28 and 28 while checked
  (`ToggleButton.kt:807-841`), which is the original's round variant with its pressed shape
  and its selected shape; the colors are `surfaceContainer` and `onSurfaceVariant`, checked
  `primary` and `onPrimary`, tonal `secondaryContainer` and `onSecondaryContainer`, checked
  `secondary` and `onSecondary`, outlined none and `onSurfaceVariant` with an outline in
  `outlineVariant`, checked `inverseSurface` and `inverseOnSurface` without an outline,
  elevated `surfaceContainerLow` and `primary`, checked `primary` and `onPrimary`
  (`ToggleButton.kt:777-796, 1017-1035, 1203-1219, 1355-1388`), as in the original. So the original is
  its origin ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)),
  and where the two differ the original's holds: the shape goes to the next over 200 ms
  along a curve, where Compose moves it by the fast spatial spring (`ToggleButton.kt:176,
  1699-1720`); a disabled button has its label in `onSurface` at 38 %, Compose's in
  `onSurfaceVariant` at 38 % (`ToggleButton.kt:787-789`); a filled or tonal button has no
  shadow under a mouse, Compose's has that of level 1 (`ToggleButton.kt:680-684`); an elevated
  button keeps the elevation 1 there, where Compose's has 3 (`ToggleButton.kt:1005`,
  `tokens/ElevatedButtonTokens.kt:52-53`); the button
  is at least 64 wide, Compose's has no least width (`ToggleButton.kt:202`); the outline
  fades over 200 ms, where Compose moves its width by the fast spatial spring and its color by
  the default effects spring (`ToggleButton.kt:1723-1751`); and it is a button that is
  selected, where Compose's has the role of a check box (`ToggleButton.kt:191`). The original
  also has the square variant, whose selected shape is round, which Compose's defaults do not
  have. Compose's `ElevatedToggleButton` is the original's `ElevatedButton` with
  `isSelected`, here a checkable `ElevatedButton`. A connected
  `MaterialButtonGroup` gives its buttons the shapes of Compose's connected group and moves
  them as Compose does: see [Button group](#button-group).
- **IconButton with Material 3 Expressive:** under `Theme.styleVariant:
  Theme.Material3Expressive` the four kinds have the original's Expressive defaults (origin:
  `material_ui`, `generated/icon_button_defaults_m3e.g.dart`,
  `filled_icon_button_defaults_m3e.g.dart`, `filled_tonal_icon_button_defaults_m3e.g.dart`,
  `outlined_icon_button_defaults_m3e.g.dart`). With `Theme.Material3` none of the following
  has an effect, and the button is what it was.

  ```qml
  Row {
      Theme.styleVariant: Theme.Material3Expressive

      IconButton { icon.name: "add"; variant: IconButton.Filled; sizeVariant: ButtonSizeVariant.Medium }
      IconButton { icon.name: "edit"; iconButtonWidth: IconButtonWidthVariant.Wide }
      IconButton {
          icon.name: "bookmark_border"; selectedIcon: "bookmark"
          variant: IconButton.Outlined; shapeVariant: ButtonShapeVariant.Square; checkable: true
      }
  }
  ```

  - `sizeVariant` is the original's `ButtonStyle.sizeVariant`, the same five values as for
    the label buttons, `Small` the default. The container is 32, 40, 56, 96 or 136 high and
    the icon 20, 24, 24, 32 or 40; the padding above and below is 6, 8, 16, 32 or 48.
    `iconSize` follows the size unless the app sets it.
  - `iconButtonWidth` is the original's `ButtonStyle.iconButtonWidth`:
    `IconButtonWidthVariant.Narrow`, `Standard` (the default) or `Wide`. It gives the padding
    at the left and the right, and so the container's width:

    | | XSmall | Small | Medium | Large | XLarge |
    |---|---|---|---|---|---|
    | `Narrow`: padding, width | 4, 28 | 4, 32 | 12, 48 | 16, 64 | 32, 104 |
    | `Standard` | 6, 32 | 8, 40 | 16, 56 | 32, 96 | 48, 136 |
    | `Wide` | 10, 40 | 14, 52 | 24, 72 | 48, 128 | 72, 184 |

  - `shapeVariant`, the pressed shape, the shape of the selected toggle button and the way
    from one shape to the next are those of the label buttons above, with the same corners
    by the size; a `radius` the app sets on the `background` stays.
  - `checkable` and `checked` are the original's `isSelected` in both levels: a button that
    is not checkable is a plain one (`isSelected: null`), with the colors of a plain one.
    The toggle button has other colors than with Material 3: the filled kind is
    `surfaceContainer` with `onSurfaceVariant` while not selected, the tonal kind
    `secondary` with `onSecondary` while selected and as a plain one else; the standard and
    the outlined kind keep theirs. The disabled fill is `onSurface` at 10 %, where Material 3
    has 12 %. The outlined kind's outline is `outlineVariant` in every state but selected,
    1, 1, 1, 2 or 3 wide by the size, and its state layer is the icon's color at 10 % while
    pressed and while focused. `color` and `disabledColor` hold as with Material 3.
    Assistive technology is told the same in both levels.
  - The tap target is padded on every platform, whatever `Theme.tapTargetSize` is; the
    density is the standard one, as with Material 3.
  - The ripple of a toggle button keeps the color the press began with, as in the
    original; with Material 3 it follows the button's color while it runs, as before.
  - Every `IconButton` follows the theme, also inside other components: the original
    keeps none of them on Material 3. That holds for `BackButton`, `CloseButton`,
    `PopupMenuButton`, the close icon of a `SnackBar`, the leading button and the actions
    of an `AppBar`, the icon buttons an app puts into a `ListTile` or a `SearchBar`, and the
    "more" button of a text selection's toolbar; the buttons of a `SideSheet` and those in a
    `ListItemRevealLayout`, which are not the original's, do so too. In its default size
    such a button measures what it measures with Material 3, but for the padded tap target
    on the desktop, and shows the pressed shape. Two of them have rules of their own. A
    `PopupMenuButton` opens its menu from its box, which is the padded tap target: on the
    desktop that box is 48 by 48 where it is 40 by 40 with Material 3, as in the original,
    so a menu that opens under its button lies 8 lower. It keeps its padding of 8 and its icon of 24 in every `sizeVariant`, as
    the original gives them to its button itself: only the container's minimum size
    follows the variant (40 by 40 up to small, 96 by 96 for large). In a
    `ListItemRevealLayout`, which has no Expressive form in its origin, a button of the
    default size keeps the measures it has there with Material 3 in both levels, the icon
    of 20 and a container that is not padded to 48 on the desktop, and takes only the
    shapes and the colors; an `implicitWidth` the app gives a button holds in both levels,
    so a strip is as wide in one as in the other; a button with another `sizeVariant` or `iconButtonWidth` is the
    app's and measures what the level gives it.
- **AnimatedIcon:** an icon that turns into another one, at a `progress` from 0 to 1, which is
  kept within these; `icon` is a value of `AnimatedIcons`. Of the original's fourteen there is
  `AnimatedIcons.PlayPause`, the triangle at 0 and the two bars at 1, which turns on its way;
  `AnimatedIcons.PlayPauseMorph` has the same ends and does not turn, and is not the original's.
  With `Theme.iconSet: Theme.MaterialSymbolsRounded` both have round corners. `size` is 24 and `color`
  that of an `Icon`. An `IconButton` takes one as its `animatedIcon`, in the place of
  `icon.name`: it is drawn in the button's color, also while that fades and while the button is
  disabled, in its `iconSize`, where the named icon would be. A button for play and pause:

  ```qml
  IconButton {
      id: button

      property bool playing: false

      Theme.styleVariant: Theme.Material3Expressive
      variant: IconButton.Filled
      sizeVariant: ButtonSizeVariant.Medium
      shapeVariant: button.playing ? ButtonShapeVariant.Square : ButtonShapeVariant.Round
      text: button.playing ? qsTr("Pause") : qsTr("Play")
      onClicked: button.playing = !button.playing

      animatedIcon: AnimatedIcon {
          icon: AnimatedIcons.PlayPause
          progress: button.playing ? 1 : 0

          Behavior on progress {
              NumberAnimation {
                  duration: Durations.short4
                  easing.type: Easing.BezierSpline
                  easing.bezierCurve: Easings.legacy
              }
          }
      }
  }
  ```

  The button takes the item over: its `parent`, `x` and `y` are the button's to set, and taken
  out of the button it has no parent. An icon is for one button; given to a second one it moves
  there, and the first shows none until its `animatedIcon` is set anew. An `IconButton` without
  one takes about half a percent more work to make than before there was one; its file names the
  type, so every app with an `IconButton` loads `QtQuick.Shapes`.

  The icon moves nothing by itself and draws nothing anew while the progress stands still. The
  original names no time and no curve for it: its `progress` is an animation of the app's, and
  the example in its documentation lets one run to and fro in 2 s without a curve, to show it.
  The 200 ms and the curve above are those with which the button's shape changes, so that both
  move as one; they are this project's choice for the example. A change of mind on the way turns
  round where the icon is, and a `NumberAnimation` takes its whole time for the way back, where
  `reverse()` of the original's controller takes the share of it that is left. The icon tells
  assistive technology nothing: the button's `text` says what a click does. Its two ends are the
  signs `play_arrow` and `pause` of `Icon`, to a sixtieth of a pixel at the size 24.
- **FloatingActionButton with Material 3 Expressive:** the original then builds the button
  on its `ButtonStyleButton` with Expressive defaults (origin: `material_ui`,
  `generated/fab_defaults_m3e.g.dart`). The extended button's padding is 16 at both ends,
  with and without an icon, where Material 3 has 20, and 16 before an icon; its label has
  the text style `titleMedium`. In all four types the state layer is the foreground color,
  the app's `foregroundColor` too, at 10 % while pressed, 8 % while hovered and 10 % while
  focused, and the press has no second color under its ripple; the shadow has the color
  scheme's `shadow`; the icon's color follows a change over 200 ms as the label's does. The
  sizes (56 high for the extended button, 56, 40 and 96 for the regular, the small and the
  large one), the corners (16, 16, 12 and 28, in every state), the icons (24, and 36 in the
  large one), the elevations, the tap target of the theme and the look of a disabled button
  are those of Material 3. It has no `sizeVariant` and no `shapeVariant`: the original's
  has neither, its sizes are its four types.
- **FloatingActionButton:** the original's button in its four forms, chosen by `type`, which
  is what the original's constructor chooses: `FloatingActionButton.Extended` (the
  default), `icon.name` with `text` or a `text` alone, 56 high on every platform;
  `FloatingActionButton.Regular`, a square of 56 with corners of 16 and an icon of 24;
  `FloatingActionButton.Small`, 40 with corners of 12 and an icon of 24; and
  `FloatingActionButton.Large`, 96 with corners of 28 and an icon of 36. All have a shadow
  that a mouse raises, and a disabled one looks like an enabled one, as in the original.

  ```qml
  FloatingActionButton {
      type: FloatingActionButton.Small
      icon.name: "add"
      tooltip: qsTr("Create")
  }
  ```

  The three squares show `icon.name` in their middle and no label: a `text` is not drawn and
  makes them no wider, and is still the name assistive technology hears; without a `text`
  the `tooltip` is that name, as in the original, where it is all such a button says, and it
  is the description in either case. A `type` that is none of the four is the regular
  button. Where the theme pads tap targets (iOS, Android) the small button is a control
  of 48 with its container of 40 in the middle; the visual density changes none of them. The
  extended button's label is one line whatever the width. The default is the extended form,
  the one this type had at first, where the original's unnamed constructor makes the regular
  one. The app places it. The original's default place is 16 from the edges, above the
  window's lower inset and above a fixed `SnackBar`, whose height is 0 while it is closed:

  ```qml
  FloatingActionButton {
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      anchors.rightMargin: 16 + parent.SafeArea.margins.right
      anchors.bottomMargin: 16 + Math.max(parent.SafeArea.margins.bottom, snackBar.height)
      icon.name: "add"
      text: qsTr("Create")
  }
  ```

  Above a bottom bar only the part of the inset counts that the bar does not cover, above
  the on-screen keyboard none of it. A floating `SnackBar` does not move the button in the
  original; it is shown above it.
- **SegmentedButton:** its segments are `ButtonSegment` declarations (`label`, `iconName`,
  `enabled`), told apart by their index. A segment has a label, an icon or both; one without
  a label shows its icon alone, or after the check while selected, and its `tooltip` is its
  name for assistive technology. `selected` is a list of indices that the app
  owns: a tap only asks for a new one with `selectionChanged(selection)`, by the
  original's rules (`multiSelectionEnabled`, `emptySelectionAllowed`). The selected
  segment shows a check (`showSelectedIcon`, `selectedIconName`); `enabled: false`
  disables the whole button. A segment's `tooltip` shows over it, and its
  `buttonObjectName` is the `objectName` of its button, for tests. Every segment is as
  wide as the widest, and a width given to the button is split equally. A label that does
  not fit wraps, and the segments grow with it; where a height given to the button is too
  low for its lines, what reaches beyond the outline is cut there, as in the original. Not
  ported: the vertical direction, and the outline in two colors where only some segments
  are disabled.
- **FilterChip:** the original's filter chip, and with `elevated: true` its
  `FilterChip.elevated`. `text` is its label and `checked` the
  original's `selected`; it is `checkable` from the start, so a tap toggles it and
  `toggled()` tells of it, where the original only calls `onSelected` and leaves the change
  to the app. A selected chip shows a check mark before its label and grows by its room
  (`showCheckmark`). `avatar` is an item before the label, an `Icon` for example, which gets
  the chip's size and color for icons; the check mark of a selected chip is then drawn over
  it. `tooltip` shows a tooltip over the chip. `enabled: false` is the original's chip
  without `onSelected`. Several chips stand in a `Wrap` or a row of the app's. A chip that
  is given a size keeps the container it wants, in its middle, as the original's does, and
  only one that is given less has a smaller one, with its label cut. A chip with an empty
  `text` is a square as high as a chip, with its `avatar` in the middle: a chip of an icon
  alone, where the original keeps room for the empty label (see
  [Known differences](known-differences.md)). Give it an `Accessible.name` or a `tooltip`,
  its name for assistive technology. A selected chip has a slight shadow while a pointer
  presses it, as the original's has; an elevated one has it always while it is enabled, so
  an item that clips its children has to leave room for it.
  Not ported: the properties for other colors, shapes and paddings of the label.

  With Material 3 Expressive (origin of the springs: Compose Material 3, `Chip.kt`) the room
  of the check mark or the avatar and the room of the delete icon open by the fast spatial
  spring and close by the default effects spring, in the place of the 150 ms of the
  original's drawers, and what is in them fades in by the slow effects spring and out by the
  fast effects spring, which the original does not have. With the expressive scheme a chip
  that is selected is a little wider than it will be for a moment. The check mark is still
  drawn stroke by stroke, as the original draws it.

  `deletable: true` is the original's chip with `onDeleted`: it has a delete icon after its
  label (`deleteIcon`, an icon's name, "clear" by default), and the end of the chip is a
  button of its own. A tap there, at any height of the chip, tells `deleted()` and neither
  toggles nor clicks the chip; what a deletion does is the app's. The Tab key reaches the
  delete button after the chip, and Space, Return and Enter delete there.
  `deleteButtonTooltipMessage` ("Delete" by default) is that button's tooltip and its name
  for assistive technology; with an empty message the button has no tooltip and is named
  "Delete". A disabled chip keeps the icon, cannot be deleted and shows no tooltip of the
  delete button.

  ```qml
  Wrap {
      spacing: 8

      FilterChip {
          text: qsTr("Albums")
          checked: true
      }

      FilterChip {
          text: qsTr("On this device")
          avatar: Icon {
              name: "download_done"
          }
          onToggled: library.onlyLocal = checked
      }

      FilterChip {
          text: qsTr("Jazz")
          deletable: true
          onDeleted: genres.remove(text)
      }
  }
  ```
- **Chip, ActionChip, ChoiceChip, InputChip:** the original's other chips. They share the
  sizes, the `avatar`, the delete button and the springs or drawers of their two rooms with
  `FilterChip` above.
  - `Chip` only shows something: it takes no tap, no focus and no key, shows no state, and a
    press on it goes to what lies behind it. With `deletable: true` its delete button is the
    one thing in it that works; the icon is "cancel", a cross in a disc. For assistive
    technology it is a text.
  - `ActionChip` does something: `clicked()` is the original's `onPressed`. With an icon as
    `avatar` it is Material 3's assist chip, without one its suggestion chip.
    `elevated: true` is `ActionChip.elevated`.
  - `ChoiceChip` is one choice of a set, and looks as a `FilterChip`. A tap toggles `checked`;
    that only one of the set is chosen is the app's, with a `ButtonGroup` for example.
    `elevated: true` is `ChoiceChip.elevated`.
  - `InputChip` stands for something the person put in. A tap is `clicked()`; with
    `checkable: true` it toggles `checked` (the original's `onSelected` in the place of
    `onPressed`). `interactive: false` is a chip with neither: it takes no tap, keeps its
    colors while it is `deletable`, and looks disabled otherwise. Its `tooltip` shows while it
    is disabled too, as the original's does.

  What a type does not have in the original (`checkable`, `checked`, `showCheckmark` and
  `deletable` of an `ActionChip`, `deletable` of a `ChoiceChip`, `checkable`, `checked`,
  `showCheckmark` and `tooltip` of a `Chip`) is there as a property of what the five are made
  of and is not meant for it.

  With Material 3 Expressive `ChoiceChip` and `InputChip` move as `FilterChip` does, the
  counterparts of Compose's filter and input chip. `ActionChip`, Compose's assist and
  suggestion chip, and `Chip`, which Compose does not have, are the same in both levels.

  ```qml
  ActionChip {
      text: qsTr("Play all")
      avatar: Icon {
          name: "play_arrow"
      }
      onClicked: player.playAll()
  }

  InputChip {
      text: qsTr("Ada")
      deletable: true
      onDeleted: people.remove(text)
  }
  ```
- `Divider`, `ListTile` and `LinearProgressIndicator` have no width of their own; give
  them one. A divider is one logical pixel thick, a `thickness` of 0 is a hairline of one
  screen pixel ([decision 0016](decisions/0016-divider-thickness.md)).
- A progress indicator without a value is `indeterminate: true`.
- An `Icon` in a tile has the tile's icon color unless it sets its own `color`, which wins
  in every state of the tile.
- A tile's `title` and `subtitle` are strings; `titleContent` and `subtitleContent` put
  items in their place (a row of buttons, say), as wide as the room of the texts and
  placed by their `baselineOffset`. On a `ListTile`, `titleTextStyle` and
  `subtitleTextStyle` take a style of `Theme.textTheme` for font and line height (the
  color stays the tile's), and
  `titleElide`, `subtitleElide`, `titleMaximumLineCount` and `subtitleMaximumLineCount`
  cut the texts, which wrap by default: the overflow and maxLines of a `Text` that an app
  gives the source as its title or subtitle. `interactive: false` on a `ListTile` or an
  `ItemDelegate` makes a row that only shows something: enabled colors, but no tap, focus or state. A press on such a
  row goes to what lies behind it, in a list to the list. The texts of a tile, and of an
  `ItemDelegate`, go over to their new color in 200 ms when it is selected or enabled, or no
  longer; the icons change at once, as in the source. A delegate that a view with `reuseItems`
  gives to another row, or that gets another title, shows the new color at once.
- `dimmed: true` on a `ListTile` is the source's `enabled: false`: the row looks disabled and
  takes no tap, while a button in it works. Qt's `enabled: false` takes the button along.
- A `Label` as `leading` or `trailing` of a `ListTile` has `leadingAndTrailingTextStyle`,
  `labelSmall` by default, in the color of the subtitle, unless the app gave it a font or a color
  of its own.
- `Switch` and `SwitchListTile` are the source's switch with its motion: the thumb goes to
  the other side and can be dragged there, a held press grows it, and a press, a mouse and
  the keyboard focus show the circle around it. The switch in a tile is a whole switch; a tap
  beside it toggles it too. A `Switch` inside a delegate of a `ListView` with `reuseItems`
  shows the way to the value of its new row unless the delegate calls its `settle()` in
  `ListView.onReused`; a `SwitchListTile` that is the delegate does that itself. Icons in the
  thumb are not ported.
- **Switch with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `Switch.kt`): the thumb goes to the other side by the fast spatial spring, in the place
  of the 300 ms along the original's curve, and its size goes from what it is to that of
  its end by the same spring, in the place of the stretch over 34 by 22. With the
  expressive scheme the thumb goes a tenth of its way beyond the end, and is that much
  larger or smaller there, before it rests; with the standard scheme hardly at all. A
  drag stays the pointer's, and the spring takes the thumb from where it is let go, its
  size from the 28 of a thumb that is held.

  ```qml
  Switch {
      Theme.styleVariant: Theme.Material3Expressive
  }
  ```
- **CheckBox with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `Checkbox.kt`; also `CheckboxListTile`): the mark is drawn by the default spatial spring
  from the begin of the way, in the place of the second half of the 200 ms, and not beyond
  its end; the fill, the side and the mark's color go between those of the original's two
  states by the default effects spring when the box is checked and by the fast one when it
  is unchecked, in the place of the first quarter and the first half; a box that is
  unchecked keeps its mark for 100 ms while that fades, where the original's is gone at
  once. Between the check and the dash the one is drawn back and the other drawn, the
  original's way, by the default spatial spring over its two halves, also from the dash to
  the check, which the original shows at once. A disabled box has its fill and its side at
  once. The shrinking of the box by a pixel on its way and the reaction stay on the
  original's 200 ms.
- **RadioButton with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `RadioButton.kt`; also `RadioListTile`): the dot's radius goes between none and the
  original's 4.5 by the fast spatial spring, beyond 4.5 on its way with the expressive
  scheme and never below none, and the color of the ring and the dot between those of the
  two states by the default effects spring, at once while the button is disabled; both in
  the place of the 200 ms.
- **TabBar with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `TabRow.kt` and `Tab.kt`): the indicator's left end and its width go, each on its own, by
  the default spatial spring from what is shown to where the original's indicator rests
  below the chosen tab, in the place of the 300 ms and of the original's way between
  (linear, or elastic with one end ahead); with the expressive scheme the indicator goes a
  little beyond its rest. The color of the tab that is chosen comes by the default effects
  spring, that of the tab that was goes by the fast one, each tab from the color it has. A
  bar that scrolls goes to the original's place for the tab by the default spatial spring,
  from rest, and not beyond its ends. Another tab chosen on the way bends the indicator
  and the colors without a step. The pages of a `TabBarView` keep their 300 ms, and while
  a finger moves them the bar shows the original's indicator for their place. At rest the
  bar is that of Material 3.
- **Menu with Material 3 Expressive** (origin: Compose Material 3, `Menu.kt`,
  `MenuDefaults.kt`; so also the menu of a `PopupMenuButton` and of a `MaterialButtonGroup`): a
  menu takes the form of Compose's grouped menu by the level alone. In Compose that is another
  menu than its `DropdownMenu`, which looks the same with every theme
  ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)).

  ```qml
  Menu {
      MenuGroup {
          title: qsTr("Edit")

          MenuItem { text: qsTr("Rename"); icon.name: "edit"; trailingText: qsTr("F2") }
          MenuItem { text: qsTr("Delete"); icon.name: "delete" }
      }

      MenuGroup {
          MenuItem { text: qsTr("Hidden files"); checkable: true }
      }
  }
  ```

  - `MenuGroup` puts its entries on a surface of their own, 2 from the next group
    (`MenuDefaults.kt:173`), with the corners 16 at the outer ends of the menu and 8 between
    the groups (`MenuDefaults.kt:197-207, 944-994`), at the elevation 3. `title` is a label
    above the entries. A menu without a group is one group, and entries beside groups are a
    group of their own. The entries are the menu's, so keys, closing and `itemAt()` work as in
    any menu; `count` also counts one separator of the menu's own between two groups that have
    entries. `insertItem()`, `addItem()`, `takeItem()` and
    `removeItem()` change a group, also while the menu is open, and a group whose entries are
    all gone gets new ones at its place. A `Repeater` works beside
    groups, where its entries come after them, but not in one: use an `Instantiator` there. A
    group that is added in the menu's `onAboutToShow` comes with the opening after that.
    A menu that is shown natively ([decision 0022](decisions/0022-a-tool-may-make-a-menu-native.md))
    has the platform's separator between two groups, and no titles.
    With `Theme.Material3` the groups are one menu with a divider between two of them, and the
    title is not shown.
  - `Menu.grouped` false, with either level, puts the entries of all groups into the menu as if
    they had none: no divider, no room and no separator of a native menu between two groups, no
    title, and with this level one surface with the corners of one group. `count` and `itemAt()`
    are those of the entries alone then: the separators between the groups are gone, not
    hidden. It may be bound to a setting and change while the menu is open, for example
    `grouped: Theme.styleVariant === Theme.Material3Expressive`.
  - A `MenuItem` is 48 high with a container of 44, 4 from the sides (`Menu.kt:2060,
    2381-2383`), and higher with more lines: its container has 12 around the content, and an
    entry with a `supportingText` 2 more above and below that. It has the corners 12 at the ends of its group and 4 elsewhere
    (`MenuDefaults.kt:219-229, 892-942`). It draws `icon.name`, `supportingText`,
    `trailingText` and `trailingIcon`, which it does not with `Theme.Material3`, the icon in
    `icon.color` where that is set. `icon.source` is not drawn, and an icon name that the font
    lacks leaves the room of the icon empty, with a warning. For assistive technology
    `supportingText` and `trailingText` are a text in the entry, beside its name; its
    `Accessible.description` is left to the app. An entry with a `contentItem` of its own has it where the texts of the others
    begin, 16 from the side. With `checkable`
    it is selected while `checked`: filled, with the corners 12 and `selectedIcon`, a check by
    default. Corners, container and icon move by springs then (`Menu.kt:2013-2020,
    2069-2094`). The menu closes when an entry is chosen, a checkable one too, so that motion is
    seen while the menu fades, or in full where an app writes `checked` in an open menu. For
    one of several use Qt's `ButtonGroup`.
  - `Menu.colors` is `Menu.Standard` (surfaceContainerLow, selected tertiaryContainer) or
    `Menu.Vibrant` (tertiaryContainer, selected tertiary), for more emphasis.
  - A menu with a `contentItem` of the app's own, such as a list with a header, has one surface
    behind all of it, with the corners 16, since the menu does not know where its entries are.
    They have the colors of the level and of `colors`, a selected one its fill and its corners
    of 12; the others have the corners 4 of an entry in the middle, wherever they are. Between
    two groups lies a line, with the title of the second one under it; the title of the first
    group is not shown there. A menu without an entry that is shown is a surface 16 high, as
    with `Theme.Material3`.
  - A `MenuSeparator` stays a line, 12 from the sides and 5 high, and makes no group.
  - A group that a mouse has been on and has left has 8 on all corners until it comes back
    (`Menu.kt:286-307`).
  - The menu is scaled from 0.8 by the fast spatial spring and fades by the fast effects spring
    (`Menu.kt:1884-1908`), from the middle of what it has in common with the item it belongs
    to, or from the edge nearer to it (`Menu.kt:2216-2242`). `opened()` comes when the springs
    rest, `closed()` when the menu is not seen any more.
  - Compose has no menu bar and no type for a submenu. The bar is that of Material 3, and its
    menus, those of a `MenuAnchor` and submenus have this form and its springs. The arrow of a
    submenu is 20 and in the place of `trailingIcon`. A submenu is where it is with
    `Theme.Material3`, its first entry level with its entry; the sample that Compose's documentation
    names puts another popup at the end of an item (`Menu.kt:194-196, 250-252, 1734-1785`), 2
    lower. `colors` and `grouped` are set for each menu: a submenu takes neither from the menu it
    belongs to.
  - The scenes of `tools/compose_reference` for this form are recorded (its README, "Open",
    has their names and the pairs that deviate). Still unconfirmed against the running
    original: `item_reselect_mid_way` (that the corners turn from rest and the icon with its
    velocity). How far the menu goes beyond its size when it opens is compared at the lower
    edge of the first of two groups only; elsewhere the recording cuts it off. That a mouse on
    an entry is one on its group is what the original's side of `group_hover_leave` shows; the
    port's side has a test of its own for it (`tests/auto/menu/tst_menuselection.cpp`,
    `groupHoveredAndLeft`) and no series.
- **SnackBar with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `SnackbarHost.kt`; so also the bar of a `SnackBarMessenger`): the share of its height by
  which the fixed bar rises and the floating bar is uncovered is the fast spatial spring's,
  kept within the bar, and the opacity of the floating bar the fast effects spring's, both
  in the place of the 250 ms. Compose scales its bar from 0.8; here the original's rise has
  that spring. The fixed bar does not fade, and the box of a floating bar that leaves keeps
  its height, as in the original. A bar shown again while it leaves goes on from where it
  is.
- **Tooltip with Material 3 Expressive** (origin of the spring: Compose Material 3,
  `Tooltip.kt`): the opacity is the fast effects spring's, in the place of the 150 ms in and
  the 75 ms out. Compose also scales its tooltip from 0.8 by the fast spatial spring; the
  original's has its size at once, and so has this one.
- **TextField and MultilineTextField with Material 3 Expressive** (origin of the springs:
  Compose Material 3, `internal/TextFieldImpl.kt`): the label goes between the original's
  two places and sizes, and the gap of an outline opens, by the fast spatial spring; with
  the expressive scheme the label is carried a little beyond both places, above its floated
  one and below its resting one, as Compose's is from the top edge of its field; the
  border's width goes between 1 and 2 by that spring, and is drawn as wide as the spring
  says while it moves, also beyond 2 and below 1; the colors of the label and of the border go from the color shown to that of the
  state by the fast effects spring; the prefix fades by the fast effects spring; all in the
  place of the 167 ms. The hint has the opacity 1 with the focus and, without it, in an
  empty field without a label, and none otherwise, and a field with a text does not show
  it: so it fades by the slow effects spring when an empty field gets
  the focus or a field without it is emptied, and by the fast one otherwise, in the place
  of the 20 ms. The border of a disabled field, and of one that becomes enabled, has its
  color and its width at once.
- **ListTile with Material 3 Expressive** (origin of the spring: Compose Material 3,
  `ListItem.kt`; so also `ItemDelegate`, `SwitchListTile`, `CheckboxListTile` and
  `RadioListTile`): the colors of the title and the subtitle go from the colors shown to
  those of the state by the default effects spring when the tile is selected or enabled, or
  no longer, in the place of the 200 ms.
- **ReorderableListView with Material 3 Expressive** (origin: Compose Material 3, `ListItem.kt`,
  `tokens/ReorderListTokens.kt`): what lies behind the dragged row goes from `surface` to
  `tertiaryContainer`, and the handle to `onTertiaryContainer`, by the spring for default effects,
  its corners to 16 and its elevation to 8 by the fast spatial spring, and back when the row is let
  go. The texts and icons of the row are the app's. With a `proxyDecorator` of an app only the
  handle's color changes.
- **SegmentedButton with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `SegmentedButton.kt`): when the check of a segment comes or goes, its label, or the icon
  in its place, goes from where it was to where the original lays it out now by the fast
  spatial spring, a little beyond with the expressive scheme; the check grows from nothing
  at the lower left corner of a box as high as the label's line, in whose middle it lies,
  by that spring while it fades in by the default effects spring,
  and is gone at once when it goes; a segment's own icon and the check fade into each other
  by the default effects spring. The original's segment changes at once. The shape and the
  sizes of the segments stay those of Material 3. A `SegmentedButton` without a `width` of
  its own still changes the width of its segments at once when a check comes, as the
  original does; the label then moves by what is left of its way inside the segment.
- **SearchBar with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `internal/TextFieldImpl.kt`, the text field in its search bar): the hint of a bar without
  the focus that is emptied comes by the slow effects spring, in the place of the 20 ms; one
  with the focus has its hint back at once. Nothing else of the bar moves by a spring.
- **SearchAnchor with Material 3 Expressive** (origin: Compose Material 3, `SearchBar.kt`,
  `ExpandedFullScreenContainedSearchBar` and `ExpandedDockedSearchBarWithGap`, the two forms it
  marks as expressive). In full screen the field stays a pill on a page in `surfaceContainerLow`,
  without a line below it: it goes from its place in the page to the top, 8 from the sides, by the
  fast spatial spring, there and back, a little beyond its width where the scheme swings, and the
  page fades in with it. Docked, the field stays where it is, and the suggestions lie 2 below it on
  a surface of their own, as high as they are, at most to half of the window's height, over a
  scrim; where less than 240 is left below the anchor, the field moves up. The surface unrolls by
  the default spatial spring and goes by the fast one, and what is on it slides in from half of the
  height it has at first. In both the suggestions fade in 100 ms after 50 ms and out in 100 ms,
  there is no shadow, and the bar below stays as it is. `shrinkWrap`, `dividerColor` and
  `viewPadding` have no effect there.
- `Slider` is the source's slider in its look of 2023, the source's default, with Qt's
  properties. A `stepSize` makes it discrete, with tick marks where they have room and with
  `label`, a text for the value, above the thumb while it is dragged. `secondaryTrackValue` is
  a second value, what is buffered of a song for example. `moved()` tells each value a user
  chooses, `changeEnded()` once the last one, also when a list took the touch in the middle of
  a drag. While a finger or a mouse is down the thumb stays with it, whatever value the app
  sets. A range should be a multiple of `stepSize`: else the last step ends before `to`. The
  label is the slider's name for assistive technology unless the app gives one, so a slider
  with a label needs an `Accessible.name` ("Volume"). Not ported: the look of
  `year2023: false`, vertical sliders, `allowedInteraction`,
  `Slider.adaptive`, other shapes.
- `RangeSlider` is the source's slider with two thumbs, with Qt's properties: `first.value`,
  `second.value`, `setValues()`. A press takes the nearer thumb; where both are within 24 pixels
  the direction of the drag chooses. The thumbs of a slider without steps stay 8 pixels apart
  while one is dragged, with a `stepSize` they may meet. `startLabel` and `endLabel`, texts for
  the two values, show above the thumbs of a slider with steps while one is dragged.
  `first.moved()` and `second.moved()` tell each value a user chooses, `changeStarted()` and
  `changeEnded()` come once around a tap or a drag, for a key they do not come, as in the
  source. Each thumb is a stop of the Tab key. A slider with steps should have a range that is a
  multiple of `stepSize`. Its look is the source's default, which for this slider is still the
  one of Material 2, with a paler inactive track than the `Slider`'s. Give it an
  `Accessible.name`: assistive technology finds two sliders of that name. Not ported: the look
  of `year2023: false`, vertical sliders, `padding`, and of `SliderTheme` the shapes, the colors,
  `thumbSelector` and `minThumbSeparation`.

  ```qml
  RangeSlider {
      id: year

      Accessible.name: qsTr("Year")
      from: 1960
      to: 2030
      stepSize: 10
      first.value: 1990
      second.value: 2010
      startLabel: year.first.value
      endLabel: year.second.value
      onChangeEnded: library.filter(year.first.value, year.second.value)
  }
  ```
- `TabBar` with its `TabButton`s is the source's `TabBar`, and Qt's in use: `currentIndex`,
  a `Repeater` of tabs, `TabBar.tabBar` and `TabBar.index`. `variant` chooses
  `TabBar.Primary` (the default, the indicator below the label) or `TabBar.Secondary` (below
  the whole tab); `text`, `icon.name` or both make a tab; `scrollable: true` gives the tabs
  their own widths, begins 52 after the start and rolls to the chosen one. The indicator and
  the colors move in 300 ms when `currentIndex` changes, not when tabs join or leave. An app
  that scrolls its lists itself can do so with `contentItem`, a `ListView`: it sets
  `interactive` to false and writes `contentX`. Pages that are swiped below it: `TabBarView`
  (see [Components](#components)). With `Theme.Material3Expressive` the indicator, the colors
  and the scrolling move by springs: see "TabBar with Material 3 Expressive" above. Not
  ported: indicators of an app's own, `tabAlignment` and the theme of the tabs.
- `ScrollIndicator` is the source's `Scrollbar` without its presses, and Qt's in use:
  `ScrollIndicator.vertical: ScrollIndicator {}` in a `ListView` or a `Flickable`. It comes with
  every movement of the list, also with a `contentY` the app writes, and goes 600 ms after the
  last one, 1200 ms on iOS; a list whose content fits shows none. An app that scrolls its lists
  itself may write `active` while it does. It looks as the original's on each platform, and on
  iOS the thumb becomes shorter past an end. It lies over the list, takes no room in it and
  keeps out of the window's safe area. **The style shows a bar wherever an app puts one, on
  every platform.** The original puts one beside a vertical list by itself on the desktop, and
  none on iOS and Android: an app that wants to be like it leaves the bar out on a phone.
- `ScrollBar` is the source's `Scrollbar`, seen as a `ScrollIndicator` is and taken by its
  thumb, with a mouse or a finger. On the desktop the thumb shows the mouse and the drag by
  its color, and a press beside it scrolls by a page; on iOS it becomes thicker while it is
  held. On Android it is not `interactive` unless the app says so, as in the source. `policy:
  ScrollBar.AlwaysOn` is the source's `thumbVisibility`, and `trackVisibility: true` gives
  such a bar its track. A bar that is not seen takes no press, and a mouse near its place
  brings it back. The drag also moves a list that is not `interactive` because the app scrolls
  it itself: such a scroller hears of it by a `contentY` it has not written, with the press,
  and lets go. `stepSize`, `snapMode`, `increase()` and `decrease()` are Qt's. On the desktop
  assistive technology finds the bar also while it is not seen; it reads its value and sets
  it, 0 at the start of the list and 100 at its end. On iOS and Android it is
  `Accessible.ignored`, as the original tells nothing of it; an app may set that to false.
  There is no `ScrollView` of the style yet: Qt's Basic one keeps Basic's bars unless the app
  sets `ScrollBar.vertical` on it. Not ported: `thickness`, `radius`, `scrollbarOrientation`,
  the theme of the bar.
- `CheckBox` and `CheckboxListTile` are the source's check box with its animations, the
  error colors (`isError`) and `tristate`; the tile places the check box at the end
  (`controlAffinity`, `CheckboxListTile.Leading` puts it at the start), and the tile takes
  every tap, on the check box too. A `CheckBox` draws the box only: its `text` is its name
  for assistive technology and is not shown, unlike that of the `CheckBox` of Qt Quick
  Controls, whose place it takes in a file that imports `Material3`. For a box with a
  label use `CheckboxListTile`. With `Theme.Material3Expressive` the mark and the colors move
  by springs: see "CheckBox with Material 3 Expressive" above.
- `RadioButton` and `RadioListTile` are the source's radio button, whose ring fills with a dot
  when it is chosen; the tile has the radio button at the start (`controlAffinity`,
  `RadioListTile.Trailing` puts it at the end) and takes every tap. A `RadioButton` draws no
  `text`, as a `CheckBox`. There are two ways to choose. Qt's: the radio buttons with one
  parent, or with one `ButtonGroup.group`, let one of them be checked, and `toggled()` tells
  it. Or the app's model chooses, as in the example above: with `checkable: false` and
  `autoExclusive: false` a tap gives `clicked()` and nothing else, also one on the chosen
  button; the dot moves when the `checked` the app has bound changes, which may be later or
  never. In a group the arrow keys choose the next or the previous button and the Tab key stops
  once, as in the source's `RadioGroup`; where the app's model chooses, that takes a
  `ButtonGroup.group`, and without one every button is a stop. Name the group with
  `ButtonGroup.group`: a button does not know of a `ButtonGroup` that has it in its list
  `buttons`, and goes by its parent then. With `Theme.Material3Expressive` the dot and the
  color move by springs: see "RadioButton with Material 3 Expressive" above. Not ported:
  `toggleable`, own colors and radii, `radioScaleFactor`, the adaptive constructors.
- **Card:** a surface with the radius 12 around what is in it (`color`, `radius`,
  `elevation`). `variant` chooses the kind: `Card.Elevated`, the default, in
  `surfaceContainerLow` with the elevation 1; `Card.Filled` in `surfaceContainerHighest`
  without a shadow; `Card.Outlined` in `surface` without a shadow, with a line of 1 in
  `outlineVariant` that lies in front of what is in the card. `margin`, 4 on
  every side, is the room around the surface and part of the card's size; one side is set with
  Qt's `topInset`, `leftInset`, `rightInset` or `bottomInset`. `padding` is the room inside, 0
  by default. The card is as high as its one child asks for, so several rows go into a
  `Column`. It clips nothing, takes no tap, and lets a press that its rows do not take go on to
  the list it is in.
- **Badge:** a dot or a short text on the corner of an item, the one declared in it, typically an
  `Icon`; it is as large as that item, and what it draws reaches out of it. Without a `label` it
  is a dot of 6 (`smallSize`), with one a stadium 16 high (`largeSize`) that grows to the right
  with its text, from right to left too, as the original's. `count` writes the label, "999+"
  above `maxCount`; `isLabelVisible: false` draws no badge. `alignment` is a `Qt.Alignment`, the
  top and the end by default, and `offset` moves the large badge only. `backgroundColor`,
  `textColor`, `textStyle`, `horizontalPadding` and `verticalPadding` are the rest. Of several
  items the first counts, and without one it is the badge alone. It takes no press; assistive
  technology reads the label as a text after the item, and nothing of the dot. In an
  `IconButton`, whose icon is no item of the app's, the badge is put on the button's `iconItem`,
  with an empty item in it and with `z: 1`, above an `animatedIcon`; so it is on the `iconItem`
  of a `NavigationDestination` or a `NavigationRailDestination`:

  ```qml
  Badge {
      label: qsTr("3")

      Icon { name: "mail" }
  }

  IconButton {
      id: button

      icon.name: "mail"

      Badge {
          parent: button.iconItem
          anchors.fill: parent
          z: 1
          count: page.unread

          Item {}
      }
  }
  ```

- **CarouselView:** a row of items that is scrolled, whose items change their length as they come
  in and go out; `orientation: Qt.Vertical` makes it a column. Its items are its children, those
  of a `Repeater` among them, or come from `model` and `delegate`: then only those that are seen
  exist. It has no size of its own, and it gives each item its size, its place, its `visible` and
  its `clip`. An item is as long as it is seen and is laid out anew as it gets shorter, so a text
  in it should not wrap and a picture should be cut (`Image.PreserveAspectCrop`).

  - `itemExtent`: every item has this length, and only the first and the last one that are seen
    are shorter, down to `shrinkExtent`, 0 by default.
  - `flexWeights`: as many items as numbers are seen at rest, each as long as its number is a part
    of all of them; it wins over `itemExtent`. `[1, 7, 1]` is a large item with a small one on
    either side, `[3, 2, 1]` three lengths. Every item can be scrolled to the largest weight, with
    an empty place beside the first and the last one; `consumeMaxWeight: false` ends the carousel
    where its last item is seen instead.
  - `itemSnapping` lets it come to rest on an item. `infinite` goes round without an end; a child
    cannot be seen twice at a time, so items that do not fill the carousel twice need a `model`.
    `reverse` puts the first item at the other end, `initialItem` is the one shown first.
  - `leadingItem` is the first item that is seen; `animateToItem(index)` goes to one, in 300 ms or
    the milliseconds given as the second argument.
  - `tapped(index)` tells a tap, Return, Enter or Space. The ink of the tap lies over the item,
    which hears nothing itself; `enableSplash: false` gives the item its taps, a button in it for
    example, and `tapped` tells those it does not take. Without the ink no item takes the focus.
  - `padding` (4 on every side, or one of the four alone) is free around each item; `radius` (28),
    `backgroundColor`, `elevation` and `overlayColor` are those of its surface. The item is cut to
    the corners; `itemClip: false` leaves it as it is.

  A finger drags it, a wheel and a trackpad scroll it, a mouse does not drag. An app with a
  scroller of its own drives `flickable` with it, as in a `TabBarView`: `interactive` false, its
  values bound to `dragging` and `moving`, and `contentTaken()` tells when to let go. For
  assistive technology each item is a button that says the texts in it, or the `Accessible.name`
  the item has.

  ```qml
  CarouselView {
      width: parent.width
      height: 200
      flexWeights: [1, 7, 1]
      itemSnapping: true
      model: page.pictures
      onTapped: index => page.open(index)

      delegate: Image {
          required property url picture

          source: picture
          fillMode: Image.PreserveAspectCrop
      }
  }
  ```

- **CircleAvatar:** a circle that stands for a person: the initials (`text`), or an item in their
  place (`child`), an `Icon` for example, on `backgroundColor`, in `foregroundColor`.
  `foregroundImage` lies over it and `backgroundImage` below the text, each the URL of anything
  that Qt Quick's `Image` loads, a relative one from the document the avatar is in, cut to the
  circle and turned as the file says; until an image has loaded, and where it does not
  (`foregroundImageError()`, `backgroundImageError()`), what lies below it shows. It is 40 large;
  `radius` sets another size, `minRadius` and `maxRadius` its limits, and a width and a height
  that are set win. An image is decoded at its full size, as in the original, and there is no
  counterpart to its `ResizeImage`: give small pictures, not photos as the camera made them. A
  `Label` given as the item keeps its own font and color, so initials go into `text`. The text
  keeps its size at every `Theme.textScale`. Another radius, background color or image comes in
  200 ms. It takes no press, and an image means nothing to assistive technology: say who it is in
  the name of what the avatar stands in. As the `leading` of a `ListTile` it has its own size; in
  a chip it is given the size of the chip's slot:

  ```qml
  ListTile {
      width: parent.width
      title: qsTr("Ada")

      leading: CircleAvatar {
          text: qsTr("A")
          foregroundImage: page.pictureUrl
      }
  }

  FilterChip {
      text: qsTr("Ada")

      avatar: CircleAvatar {
          width: parent?.width ?? 0
          height: width
          text: qsTr("A")
      }
  }
  ```

- **ReorderableListView:** a `ListView` whose rows the person drags into another order. Model,
  delegate, header, footer, orientation, margins and scrolling are the `ListView`'s own, and the
  list never changes the model: `reorderItem(oldIndex, newIndex)` says what the app moves. On
  macOS, Windows and Linux each row gets a handle at its end, over the row; elsewhere a long press
  picks the row up (`Theme.platform`). With `buildDefaultDragHandles: false` the rows have handles
  of their own: whatever lies in a `ReorderableDragStartListener` drags the row at once, in a
  `ReorderableDelayedDragStartListener` after a long press. `reorderStart(index)` and
  `reorderEnd(index)` tell when a row is picked up and let go, `reordering` is true from then until
  it has landed, `cancelReorder()` puts it back. `proxyDecorator` is a component for what lies
  behind the dragged row, `dragBoundary` an item the row does not leave,
  `autoScrollerVelocityScalar` how fast the list scrolls while the row is held beyond an edge:

  ```qml
  ReorderableListView {
      model: ListModel {
          id: songs

          ListElement { name: "First" }
          ListElement { name: "Second" }
      }
      delegate: ListTile {
          required property string name

          width: ListView.view.width
          title: name
      }
      onReorderItem: (oldIndex, newIndex) => songs.move(oldIndex, newIndex, 1)
  }
  ```

- **ExpansionTile:** a `ListTile` with an arrow that shows its `content` below it and hides it
  again, in 200 ms. `content` is one item with everything in it; it is made when the tile opens
  and goes when it has closed, and the tile makes it as wide as itself. A tap turns `expanded`
  and gives `toggled()`. With `expandable: false` the app's model has it: a tap gives
  `clicked()` and nothing else, which is the way for a list, whose rows come and go:

  ```qml
  Card {
      width: parent.width

      Column {
          width: parent.width

          ListTile { width: parent.width; title: qsTr("Album") }
          ExpansionTile {
              width: parent.width
              title: qsTr("Tracks")
              expandable: false
              expanded: page.tracksShown
              onClicked: page.tracksShown = !page.tracksShown
              content: Column {
                  Repeater {
                      model: 12

                      ListTile { required property int index; width: parent.width; title: index }
                  }
              }
          }
      }
  }
  ```

  A tile that is open when it is made shows its content at once. `headerItem` is its `ListTile`:
  a name or a press action of the app's own for assistive technology is set there, and a test
  taps it. Not ported: the source's controller, `maintainState`, an item of the app's own in
  place of the arrow, colors, shapes and paddings as properties.
- **ExpansionPanelList:** panels one below the other that are one piece of material while they
  are closed, and of which an open one parts from its neighbors. Its children are
  `ExpansionPanel`s with a `header` and a `body`, one item each; a `ListTile` as header has
  `interactive: false`. A tap on the arrow, or with `canTapOnHeader` on the whole header, turns
  the panel's `expanded` and gives the list's `toggled(panelIndex, expanded)`. With
  `expandable: false` the app's model has it, and a tap only gives `toggled()`. With `radio`
  at most one panel is open: the list has the state itself, by the `value` of each panel, and
  `initialOpenPanelValue` is open at first; `toggled()` tells of the panel that closes before
  the one that opens. `animationDuration` is that of the header's room and of the body; gaps,
  corners, dividers and the arrow always take 200 ms. The body is made with the panel and stays
  while the panel is closed. The list does not scroll. An app whose model only moves rows of a
  `Repeater` in it calls `forceLayout()` afterwards.
- **Stepper:** a sequence of steps, `Stepper.Vertical` (the default) or `Stepper.Horizontal`. Its
  children are `Step` declarations with `title`, `subtitle`, `label` (horizontal), `state`
  (`Step.Indexed`, `Editing`, `Complete`, `Disabled`, `Error`), `isActive` and `content`, an item
  that stays with everything typed into it. The app owns `currentStep`: a tap gives
  `stepTapped(step)`, the buttons below the content `stepContinue()` and `stepCancel()`, which
  `continueEnabled` and `cancelEnabled` switch off; `controls` puts an own component in their
  place. A vertical stepper is as high as its content and belongs into the `Flickable` of the
  page, which a tap scrolls to the step; below the header of a horizontal one the content scrolls
  when the stepper is given less height than it wants:

  ```qml
  Stepper {
      id: stepper

      width: parent.width
      onStepTapped: step => stepper.currentStep = step
      onStepContinue: stepper.currentStep += 1
      onStepCancel: stepper.currentStep -= 1
      continueEnabled: stepper.currentStep < 1
      cancelEnabled: stepper.currentStep > 0

      Step {
          title: qsTr("Address")
          isActive: stepper.currentStep >= 0
          content: TextField { labelText: qsTr("Street") }
      }
      Step {
          title: qsTr("Payment")
          isActive: stepper.currentStep >= 1
          content: Label { text: qsTr("By invoice") }
      }
  }
  ```
- **CalendarDatePicker:** a month to choose a day from, with arrows and a swipe to the months
  beside it and a list of years behind its title. `firstDate` and `lastDate` are the range,
  `initialDate` the day that is selected at first, `selectableDayPredicate` says which days can be
  chosen. A choice comes with `dateChanged(date)`, a new month with `displayedMonthChanged(month)`,
  and `selectedDate` tells the choice. Dates are QML's dates, made with `new Date(year, month,
  day)`, months from 0. Where the clocks go forward at midnight, as in Cairo and Beirut, QML makes
  the evening before of it on that one day of the year; `new Date(year, month, day, 12)` is right
  everywhere. What the picker gives is the start of the day in local time. A `QDate` of C++ comes
  to QML as the start of the day in UTC, which is the day before west of Greenwich: give a
  `QDateTime` from `QDate::startOfDay()` instead, or make the date in QML with `new
  Date(day.getUTCFullYear(), day.getUTCMonth(), day.getUTCDate())`. A `QDateTime` in UTC or in a
  zone of its own is the day it is in local time, also where C++ sets it on the picker itself: the
  start of a day in UTC is the day before west of Greenwich there too. The names, the digits and
  the first day of the week come from the control's `locale`. `initialDate` and
  `initialCalendarMode` count when the picker is made; `reset()` begins again with them. It has no
  fill and its own height. `dayDelegate` and `weekdayDelegate` put an own item in the place of a
  day. With Material 3 Expressive the colors of a day that is chosen, or no longer, fade by the
  default effects spring, and a month comes to rest by it after a swipe; the 200 ms of an arrow
  stay:

  ```qml
  CalendarDatePicker {
      width: 328
      firstDate: new Date(2026, 0, 1)
      lastDate: new Date(2027, 11, 31)
      initialDate: new Date(2026, 2, 14)
      selectableDayPredicate: date => date.getDay() !== 0
      onDateChanged: date => page.day = date
  }
  ```

- **YearPicker:** the list of years alone, for a choice of a year: `firstDate`, `lastDate`,
  `selectedDate` and `dateChanged(date)`. The app sets `selectedDate` itself.
- **DatePickerDialog:** a dialog to choose a date from a calendar or to type it, with the dates, the
  predicate, `locale` and the delegates of `CalendarDatePicker`. The original gives a Future; here
  `accepted()` comes for OK, with the date in `selectedDate`, and `rejected()` for Cancel, Escape, the
  back key and a press beside the dialog. OK without a chosen date is `accepted()` with an invalid
  date, where the original gives null as for Cancel: an app checks the date, as below. Every `open()`
  begins anew with `initialDate`, `initialEntryMode` (`DatePickerDialog.Calendar`, `Input`,
  `CalendarOnly` or `InputOnly`) and `initialCalendarMode`, so `selectedDateChanged()` can come then too:
  an app reads the date in `onAccepted`. The app is told of the new picker, of `entryMode` and of
  the old picker, which is null then, in this order, when a change by the button or by
  `toggleEntryMode()` is done; in a page that a `Loader` is still making asynchronously the new
  picker comes last. An opening tells of `entryMode` first and of the picker when the contents are
  made: before `aboutToShow()`, or after it in such a page.
  An app that hears of a date and closes the dialog, or opens it
  anew, has no other result of the button that was pressed before.
  With Material 3 Expressive the calendar and the field slide and fade past each other by the
  springs of the motion scheme, and the size of the dialog goes by them too; the one that goes
  keeps its looks and answers nothing any more.
  It is mirrored, with the calendar and the
  field in it, by `LayoutMirroring.enabled` and `LayoutMirroring.childrenInherit` on the window, not on
  the dialog itself:

  ```qml
  DatePickerDialog {
      id: dialog

      firstDate: new Date(2026, 0, 1)
      lastDate: new Date(2027, 11, 31)
      initialDate: page.day
      onAccepted: {
          if (!isNaN(selectedDate))
              page.day = selectedDate
      }
  }
  ```

- **InputDatePickerFormField:** its field alone, a `TextField` with an outline. `dateSubmitted(date)`
  comes with Return for a date that can be chosen; `validate()` shows the error of another text,
  `save()` gives the date with `dateSaved(date)`, and with `autovalidate` the error follows every
  change. The date is written and read in the short form of the `locale`, with two digits for the
  day and the month and four for the year; `1/5/2026` is read as well, and a year of two digits is
  one of the first century.
- **TimePicker:** an hour and a minute to choose from a dial. A tap or a drag on it chooses the
  hour and goes on to the minutes; a tap on the hour above it goes back. `initialTime` is the time
  that is chosen at first, the present one without it, `timeChanged(time)` comes with every other
  time, and `selectedTime` tells the choice. The `locale` says how a time is written: with 24 hours
  or with AM and PM, which come first in some languages; `alwaysUse24HourFormat` makes 24 hours
  everywhere. `landscape` puts the dial beside the numbers and follows the window by default; an app
  that sets it goes by the room, not by the size of the picker, which follows it. The picker has no
  fill; in portrait it is 310 x 420 by itself, and up to 467 high with a larger `Theme.textScale`;
  its dial gets smaller with it.
  `initialTime` counts when the picker is made; `reset()` begins again with it, also from a handler
  or while a finger is down, whose gesture ends then:

  ```qml
  TimePicker {
      initialTime: ({ hour: 7, minute: 15 })
      onTimeChanged: time => page.alarm = time
  }
  ```

  A time is a value of the type `timeOfDay`: `hour`, 0 to 23, and `minute`, a whole number each,
  without a day and a time zone. A property for one is `property timeOfDay alarm: ({ hour: 7,
  minute: 15 })`; a number that is left out is 0. Any other number makes a value whose `valid` is
  false, with -1 for that number; a picker refuses it as `initialTime` with a warning and keeps the
  time before. A number that is `undefined` is 0 like one that is left out, since QML does not tell
  them apart, and a text that is no number makes a value that is not valid; a text for the whole time, such
  as `"7:15"`, is not assigned at all. From a `Date` and back it goes by its two numbers. A `Date` itself becomes 0:00,
  without a word of QML:

  ```qml
  initialTime: ({ hour: date.getHours(), minute: date.getMinutes() })
  onTimeChanged: time => date = new Date(2026, 2, 14, time.hour, time.minute)
  ```

  A `QTime` property of C++ comes to QML as a `Date` as well, and the choice goes back as two
  numbers:

  ```cpp
  Q_PROPERTY(QTime alarm READ alarm NOTIFY alarmChanged)
  Q_INVOKABLE void setAlarm(int hour, int minute) { m_alarm = QTime(hour, minute); emit alarmChanged(); }
  ```

  ```qml
  TimePicker {
      initialTime: ({ hour: backend.alarm.getHours(), minute: backend.alarm.getMinutes() })
      onTimeChanged: time => backend.setAlarm(time.hour, time.minute)
  }
  ```

  With Material 3 Expressive the picker has the vibrant form of Compose Material 3: larger fields
  with corners of 16, of which the chosen one has a border, AM and PM as two buttons that are
  round by their corners until they are pressed or selected, and a lighter dial. The selector, the
  numbers and the corners of AM and PM move by springs. It is 288 wide by itself, and a `helpText`
  that is empty takes no room. What a tap and a drag do is the same in both levels.
- **DataTable:** a table whose columns are as wide as what is in them. Its children are the
  columns, `DataColumn` with a `label`, and the rows, `DataRow` with one `DataCell` for each
  column; a `Repeater` makes the rows from a model. `numeric` puts a column on the right. A row
  with `selectable: true` has a check box and turns its `selected` with a tap, which it tells with
  `toggled(selected)`; the box in the heading selects all rows (`selectAll(checked)`). A column
  with `sortable: true` gives `sort(columnIndex, ascending)`: the app sorts and says with
  `sortColumnIndex` and `sortAscending` where the arrow is. A cell has `placeholder`,
  `showEditIcon` and its own `tapped()`, `doubleTapped()` and `longPressed()`, or an item as its
  `content`. `columnWidth` is one of `TableColumnWidths`: `intrinsic(flex)`, `fixed(width)`,
  `fraction(part)`, `flex(share)`, `max(a, b)`, `min(a, b)`. Rows are 48 high; `dataRowMaxHeight:
  Infinity` lets them grow with their texts. `dataRowColor`, `headingRowColor` and a row's `color`
  are colors by state (`base`, `selected`, `disabled`, `hovered`, `focused`, `pressed`), and
  `border` is a grid with lines of their own widths. The table does not scroll, and all of its rows
  are there at once: it goes into a `Flickable`. A column or a row with `visible: false` has no
  place, and such a row is not selected with the others. After a model has only moved its rows,
  call `forceLayout()`.

  ```qml
  DataTable {
      DataColumn { label: qsTr("Name") }
      DataColumn { label: qsTr("Count"); numeric: true }

      Repeater {
          model: items

          DataRow {
              id: row

              required property string name
              required property int count

              DataCell { text: row.name }
              DataCell { text: row.count }
          }
      }
  }
  ```
- **PaginatedDataTable:** a `DataTable` in a `Card` that shows a few rows of many. Its children are
  the columns; `delegate` is a `DataRow` with a `required property int index`, the place of the row
  in all `rowCount` rows. `rowsPerPage` is 10, `firstRowIndex` the first row shown,
  `pageTo(rowIndex)` goes to a page and `pageChanged(firstRowIndex)` tells of a new one. With
  `rowsPerPageSelectable` the footer offers `availableRowsPerPage` and tells a choice with
  `rowsPerPageSelected(rowsPerPage)`; the present number has to be among them;
  `showFirstLastButtons` adds two buttons. `header`, or an item as `headerContent`, and `actions`
  stand above; with a `selectedRowCount` above 0 the header says that. `rowAvailable`, a function
  of the index, says which rows are there: the first one that is not shows a progress indicator,
  and `refresh()` asks again; it also has the rows of the page read their data again, after a model
  was sorted say, and they stay the same items. After a change of `rowCount`, `rowsPerPage` or
  `firstRowIndex` the rows are there with the next frame. `rowCountApproximate` is for a count that
  is not sure, and `showEmptyRows: false` leaves the lines of a last page that is not full out.
  Only the rows of the page exist, so what is selected is in the app's data.

  ```qml
  PaginatedDataTable {
      width: parent.width
      header: qsTr("Items")
      rowCount: items.count

      delegate: DataRow {
          id: row

          required property int index
          readonly property var item: items.get(row.index)

          DataCell { text: row.item.name }
          DataCell { text: row.item.count }
      }

      DataColumn { label: qsTr("Name") }
      DataColumn { label: qsTr("Count"); numeric: true }
  }
  ```

- **Wrap:** its children side by side, and in a further line where the width is used up, with
  `spacing` between two of a line and `runSpacing` between the lines, both 0. Qt's `Flow` has one
  spacing for both. Right to left with `LayoutMirroring`. A model that only moves rows of a
  `Repeater` in it calls `forceLayout()` afterwards. Not ported: the alignments, `direction`.
- A file that sets a property this style adds to one of Qt's controls imports
  `Material3`; with `import QtQuick.Controls` alone it runs, but qmllint reports the
  property as missing.
- The read-only properties whose names end in `Item` (`labelItem`, `iconItem`, ...) are
  the parts the image comparison measures.
  `iconItem` is also the place for a `Badge`.
- **TextField:** the style's `TextField` with the source's `InputDecoration` laid flat on it:
  `labelText`, `helperText`, `errorText`, `prefixIcon`, `suffixIcon` (icon names), `filled`,
  `border` (`TextField.Underline`, the default, or `TextField.Outline`), `fillColor`,
  `prefixText` (a text before the input that is no part of `text`, an "@" say; it shows with
  the focus or a text), `cursorWidth`, `cursorHeight` (the line's, 24), `cursorColor`,
  `selectAllOnFocus` (`true`: every focus selects the text, but a press's; `false`: none; not set:
  the tab key's on macOS, Linux and Windows), `scrollPadding` and `revealEnabled`
  (see [The on-screen keyboard](using.md#the-on-screen-keyboard)). `placeholderText` is the source's hintText: a hint that does
  not float. The field takes the width it is given; its implicit width is that of the text
  or hint plus the paddings. The on-screen keyboard begins with small letters, as the
  original's does by default; `inputMethodHints` sets something else (`Qt.ImhNone` for a
  capital at the begin of a sentence). An app that sets other hints and wants small letters
  adds `Qt.ImhNoAutoUppercase` to them. With `echoMode: TextInput.Password` Qt adds that
  there are no capitals, no corrections and no suggestions, and on iOS the field is a secure
  text entry for the system, as the original's is (Qt's own `TextField` is none there). Not
  with `TextInput.PasswordEchoOnEdit`. With
  `Theme.Material3Expressive` the label, the border, the hint and the prefix move by springs,
  in a `MultilineTextField` too: see "TextField and MultilineTextField with Material 3
  Expressive" above.
- **MultilineTextField:** the source's `TextField` with more than one line. It has the
  decoration of `TextField` (`labelText`, `placeholderText`, `helperText`, `errorText`, the two
  icons, `filled`, `border` with the values of `TextField`, `cursorHeight`, ...) and `minLines` (1) and
  `maxLines` (0, no limit): without a height of the app's the field is as high as its text
  between the two, and then the text scrolls. With a height it fills it, the source's `expands`.

  ```qml
  MultilineTextField { width: parent.width; labelText: qsTr("Description"); maxLines: 4 }
  MultilineTextField { anchors.fill: parent; border: TextField.Outline; placeholderText: qsTr("Your text") }
  ```

  `text`, `length`, `readOnly` and `inputMethodHints` are at the field, everything else of the
  text at `editor`, Qt's `TextArea` (`editor.cursorPosition`, `editor.select()`, `editor.undo()`,
  `editor.textEdited`). `flickable` scrolls the text and is as large as the part that shows. An
  app attaches a scroll bar to it, or gives it to a scroller of its own:

  ```qml
  MultilineTextField {
      id: field

      ScrollBar { id: bar; parent: field; x: field.width - width; y: field.flickable.y; height: field.flickable.height }
      Component.onCompleted: field.flickable.ScrollBar.vertical = bar
  }
  ```

  The field takes the focus for its editor: `field.forceActiveFocus()`. Tab leaves it, Return
  begins a line. `Accessible.name` and `Accessible.description` on the field reach the editor,
  which is the element for assistive technology.
- **SelectableText:** a text that can be selected and copied but not changed, in the look of a
  `Label`. It is plain text and wraps. `lineHeight` is the multiple of the font's size, as a style
  of the text theme has it, not the pixels a `Label` takes. It is Qt's `TextArea`, so
  `selectedText`, `copy()` and `selectionColor` are there.

  ```qml
  SelectableText {
      width: parent.width
      text: page.lyrics
      font: Theme.textTheme.bodyLarge.font
      lineHeight: Theme.textTheme.bodyLarge.lineHeight
  }
  ```
- **SearchBar:** the original's search bar, the pill alone; its search view is `SearchAnchor`: a
  stadium in `surfaceContainerHigh` with a shadow at the elevation 6, a `leading` item before
  the text and `trailing` items after it, 56 high. It is a text field itself, so `text`,
  `placeholderText` (the hint), `accepted()`, `textEdited()`, `inputMethodHints` and the
  attached `EnterKey.type` work on the bar as on a `TextField`, with the style's cursor,
  selection and handles. A mouse over the bar shows the ink of the whole bar, and so does a
  press beside the text's line; a press on the text is the text's. A tap anywhere on the bar
  but on a button in a slot gives it the focus and is `tapped()`. An `Icon`
  or `IconButton` in `leading` is `onSurface`, in `trailing` `onSurfaceVariant`, unless it has
  a color of its own. `constraints` holds the original's limits of its size, by default at
  least 360 and at most 800 wide and at least 56 high (`constraints.minWidth`, `maxWidth`,
  `minHeight`, `maxHeight`): it asks for `maxWidth`, takes the width it is given, and is as
  high as its line and its slots within `minHeight` and `maxHeight`, everything in the
  vertical middle (`constraints.minHeight: 48` makes a bar of 48). The Tab key goes through
  what in `leading` takes the focus, the text, then what in `trailing` takes it, and Shift+Tab
  back; an app's own `Keys` handler on the bar that accepts Tab, or its `KeyNavigation.tab`,
  keeps the key. For assistive technology it is the editable text of a search, named by its
  hint while the hint shows.

  ```qml
  SearchBar {
      id: searchBar

      width: parent.width
      placeholderText: qsTr("Search")
      EnterKey.type: Qt.EnterKeySearch
      onAccepted: songs.search(searchBar.text)

      leading: Icon {
          name: "search"
      }
      trailing: [
          IconButton {
              icon.name: "close"
              tooltip: qsTr("Clear")
              onClicked: searchBar.clear()
          }
      ]
  }
  ```

  `barPadding`, 8 by default, is the room at its start and its end.

  With `Theme.Material3Expressive` its hint fades by a spring: see "SearchBar with Material 3
  Expressive" above.
- **DropdownMenu:** a text field with a menu of its choices, one `DropdownMenuEntry` for each, with a
  `value`, a `label`, a `leadingIcon`, a `trailingIcon` and `enabled`. `selected(value)` says that one
  was chosen, or gives null for a Return while none is highlighted; `initialSelection` is the value
  of the one the field begins with, and `text` the text of the field, which a choice writes, so that
  a binding the app has on it ends:

  ```qml
  DropdownMenu {
      labelText: qsTr("Color")
      initialSelection: "blue"
      onSelected: value => root.color = value

      DropdownMenuEntry { value: "blue"; label: qsTr("Blue") }
      DropdownMenuEntry { value: "pink"; label: qsTr("Pink") }
  }
  ```

  Entries of a model are set as `dropdownMenuEntries`, a list of objects made with a `Component` and
  `createObject()`. What is typed highlights the first entry that has it (`enableSearch`), or leaves
  only those that have it (`enableFilter`); `searchCallback(entries, text)` and
  `filterCallback(entries, text)` take the place of these rules. Up and Down go through the entries,
  Return chooses, Escape closes. The field can be typed into on macOS, Linux and Windows and is a
  button on iOS, Android and Fuchsia; `requestFocusOnTap: true` or `false` decides it for all,
  and `selectOnly: true` makes it a button that can have the focus. With `closeBehavior`
  `DropdownMenu.All`, the default, or `Self` a press on an entry closes the menu, with `None` it stays.

  It is as wide as the widest of the entries it is made with needs it, or as wide as it is made: give
  it a width where its entries come later. The menu is as wide as the field at least, moved by
  `alignmentOffset` and at most `menuHeight` high. `border`, `filled`, `leadingIcon`, `hintText`,
  `helperText` and `errorText` are those of its `TextField`, which is `fieldItem`;
  `trailingIcon`, `selectedTrailingIcon` and `showTrailingIcon` are for the button at its end.
- **SearchAnchor:** a search bar with the search view it opens, or another item with one. With
  no item in it, it is a `SearchBar` with a search icon; a `SearchBar` of the app's put into it
  opens the view when it is tapped or typed into, and an `IconButton` in it calls `openView()`:

  ```qml
  SearchAnchor {
      id: anchor

      width: parent.width
      viewHintText: qsTr("Search songs")
      suggestionsBuilder: text => songs.filter(song => song.includes(text))
      delegate: ListTile {
          required property string modelData

          width: ListView.view.width
          title: modelData
          onClicked: anchor.closeView(modelData)
      }
      onAccepted: anchor.closeView()
  }
  ```

  `text` is what bar and view have in common, `isOpen` whether the view is open, `closeView(text)`
  closes it and takes over a text. `suggestionsBuilder` gets the text, with the word that is still
  being composed, and gives an array, or a `Promise` for one where the answer comes later: one to
  an older text is dropped. Or give a model of your own as `suggestions` and let it follow `text`.
  `delegate` is the row of either, and what a press on it does is up to it; `viewBuilder` puts
  something else in the place of the list. All of it exists only while the view does. `accepted()`
  and `textEdited()` tell what is submitted and typed; `accepted()` closes nothing.

  `isFullScreen` is true on iOS and Android: the view fills the window, keeps its header out of
  the safe area and lets its list scroll above the keyboard. Elsewhere it lies over the anchor, at
  least 360 x 240 and two thirds of the window high (`viewConstraints`, `shrinkWrap`), inside the
  window, and closes when the window changes its size, but not for an on-screen keyboard. It closes by its back button, Escape, the
  back key of Android and a press beside it. `viewLeading` and `viewTrailing` take the place of the
  back button and of the button that clears; `viewBackgroundColor`, `viewElevation`,
  `viewSideColor`, `viewSideWidth`, `viewRadius`, `viewBarPadding`, `viewPadding`, `headerHeight`,
  `headerFont`, `headerTextColor`, `headerHintColor` and `dividerColor` are its look,
  `inputMethodHints` and `enterKeyType` its keyboard. When the view has closed, neither the
  anchor nor the field that had it before has the focus back, as in the original. An item in the
  anchor that is no control is a button for assistive technology, named by `viewHintText` unless
  you set `Accessible.name`.

  With `Theme.Material3Expressive` it has other forms: see "SearchAnchor with Material 3
  Expressive" above.
- **Autocomplete:** a text field that offers options for what is typed into it. `optionsBuilder` is
  a function that gets the text and returns the options, an array of any values, or a Promise for
  one where they come later; an answer to an older text, or one that comes after a selection, is
  dropped. `displayStringForOption` gives an option's text, which the list shows and the field gets
  when the option is selected; `selected(option)` says so. The list shows while the field has the
  focus and there are options, below the field, above it or where there is more room
  (`optionsViewOpenDirection`: `Autocomplete.Down`, `Up`, `MostSpace`), at most `optionsMaxHeight`
  (200) high, and never behind the on-screen keyboard. The field keeps the focus: Up, Down, Page Up
  and Page Down go through the options, Command (elsewhere Control) with Up and Down to the first
  and the last, Return and Enter select the highlighted one, Escape hides the list; while the list
  shows these keys end here, so a form around the field does not hear of them, and `accepted()` of
  the field comes only for a Return without a list. Selecting writes the text of the field and so
  ends a binding the app has on it: write `fieldItem.text` instead, and hear of the choice in
  `selected()`. The field is a plain `TextField`, or the one in `fieldViewBuilder`, or one that
  stands elsewhere and is named by `field`; `fieldItem` is the one in use. `initialValue` is the
  text it begins with, and `optionsViewBuilder` a component of your own in the place of the list,
  which calls `select(option)`; what it holds, a `Button` say, does not take the focus from the
  field:

  ```qml
  Autocomplete {
      width: parent.width
      displayStringForOption: city => city.name
      optionsBuilder: text => root.cities.filter(city => city.name.toLowerCase().includes(text.toLowerCase()))
      onSelected: option => root.city = option

      fieldViewBuilder: TextField {
          labelText: qsTr("City")
      }
  }
  ```
- **ItemDelegate:** list rows can be Qt's own `ItemDelegate`: in the style `Material3` it
  is the row of a one-line `ListTile`, 56 high on touch platforms and 48 on the desktop.
  `text` and `icon.name` become the title and the leading icon, and `highlighted` shows the
  selected color. An app may give it its own `contentItem`, and then reads `highlighted`
  and `enabled` itself for its colors:

  ```qml
  ItemDelegate { width: ListView.view.width; text: model.name; icon.name: "inbox"; highlighted: ListView.isCurrentItem }
  ```
- **Dialogs:** the style's `Dialog`, which `QtQuick.Controls` apps use as before. It is
  modal, takes the focus and centers itself in the window, over a 32 % scrim with its own
  fade (`barrierColor` sets another). A tap beside it, when released, or Escape closes it
  unless `barrierDismissible: false`. While the on-screen keyboard is up it stands in the
  middle of the room above it and is not higher than that room. It keeps out of the window's
  safe area; with `useSafeArea: false` it has all of the window and may lie below a notch or
  the home indicator. The keyboard counts either way: without the safe area the room goes
  from the window's upper edge to the keyboard. `AlertDialog` adds `icon`,
  `iconColor` and `content`, a text, or `contentContent`, an item in its place (a
  `TextField`, say). Buttons are children of a `DialogButtonBox` in `footer`, or
  `standardButtons`. They keep their order on every platform, stand at the end edge 8
  apart, and stack when they do not fit.
  `titleTextStyle` takes a style of `Theme.textTheme` for the title.
- **SimpleDialog:** a `Dialog` with rows to choose from as its children: `SimpleDialogOption`
  (`text`, `clicked()`), `ListTile`, `RadioListTile` or a `Repeater` of them. Its width goes in
  steps of 56, and rows that do not fit scroll below the title (`flickable`, for a `ScrollBar`
  or a scroller of the app's own). A click does not close it, the app does. The arrow keys go from
  row to row once one has the focus; in a group of radio buttons they choose.

  ```qml
  SimpleDialog {
      id: sorting

      title: qsTr("Sort by")

      SimpleDialogOption { text: qsTr("Name"); onClicked: sorting.close() }
      SimpleDialogOption { text: qsTr("Date"); onClicked: sorting.close() }
  }
  ```
- **BottomSheet:** the source's modal bottom sheet: it rises from the window's bottom edge
  over a 32 % scrim (`barrierColor`), at most 640 wide, as high as its content up to 9/16
  of the window or, with `isScrollControlled`, the whole window. `showDragHandle`,
  `enableDrag` (drag down to close; a list inside that can scroll keeps its own drags),
  `isDismissible` (a tap on the scrim or Escape closes it), `useSafeArea`,
  `backgroundColor`. Content is its children, `width: sheet.availableWidth`. With
  Material 3 Expressive (origin of the springs: Compose Material 3, `BottomSheet.kt`,
  `ModalBottomSheet.kt`, `SheetDefaults.kt`) it rises by the default spatial spring, a
  little beyond open with the expressive scheme, where its surface reaches down to the edge,
  and sinks by the fast effects spring; a sheet that a drag lets go is taken by the default
  spatial spring with the velocity of the release, up or down, as far as its end and not
  beyond it, and one that is let go open and at rest stays as it is. The velocity of the
  release is that of Compose's own tracker, a fit over the last events of the press, and
  whether the sheet closes is still the original's rule (700 px/s downwards, or below its
  half), decided with that velocity; the sheet of Material 3 decides by the velocity of the
  original's own tracker, the same fit fed every event of the press. The scrim
  comes and goes by the default effects spring, and
  goes already while a drag holds the sheet below its half. `opened()` and `closed()` come
  when the spring rests, later than the 250 and 200 ms of Material 3, and the sheet takes no
  drag before it is open.
- **Drawer:** the source's modal drawer, `Scaffold.drawer` and, with `alignment: Drawer.End`,
  `Scaffold.endDrawer`: a surface 304 wide and as high as the window that comes in from the
  side over a 32 % scrim (`barrierColor`), rounded at its free side (`radius`). It has the
  name and the properties of Qt's `Drawer` (`open()`, `close()`, `edge`, `position`,
  `interactive`, `dragMargin`), and the original's motion. A mirrored layout turns the sides
  round; `edge` names one that stays. On the platforms of phones (`Theme.platform`) a drag in
  the strip at the window's edge (`dragMargin`, 20 and the window's inset) takes it out unless
  `enableOpenDragGesture` is false, and a drag anywhere moves the open drawer; faster than
  365 px/s it goes where the finger went, else to the nearer end. On macOS, Windows and Linux
  it is not dragged. A tap on the scrim and Escape close it unless `drawerBarrierDismissible`
  is false. `isDrawerOpen` tells whether it is open or on its way there. Its content is its
  children, `width: drawer.availableWidth`, and keeps out of the window's insets itself, at
  the top by the drawer's `SafeArea` and at its side by the window's
  (`Overlay.overlay.SafeArea`), as the drawer's own changes at the side while it moves. The
  back button of Android closes it in any case, and a `Slider` in it keeps its drags. With
  Material 3 Expressive (origin of the springs: Compose Material 3,
  `NavigationDrawer.kt`) `open()` moves it by the default spatial spring, a little beyond open
  with the expressive scheme, where its surface still begins at the window's edge, and
  `close()` by the fast effects spring; a drawer that a drag let go settles as with
  Material 3:

  ```qml
  Drawer {
      id: drawer

      ListTile {
          y: drawer.SafeArea.margins.top
          width: drawer.availableWidth
          title: qsTr("Settings")
          onClicked: drawer.close()
      }
  }
  ```

- **StandardBottomSheet:** the source's standard bottom sheet in its persistent form,
  `Scaffold.bottomSheet`: a surface at the bottom of the page while the page behind it stays
  usable. It is an item of the page and no popup: give it the room the sheet may take
  (`anchors.fill: parent` in the page's content) and declare it after what it lies over. The
  surface stands at the bottom of that room, in its middle, at most `maxWidth` wide (640,
  the source's default constraints; `Infinity` for a surface as wide as the room), as high
  as its content's `implicitHeight` and no higher than the room; only the surface takes the
  pointer. It has the modal sheet's surface (`backgroundColor`; `radius`, the radius of its
  upper corners, 28 as the source's default shape and 0 for square corners), no drag
  handle, no animation and no `close()`, as the source's persistent sheet has none. Content
  is its children, `width: sheet.availableWidth`. What moves it is a
  `DraggableScrollableSheet` with `expand: false` as its content: the surface is as high as
  that sheet is at the moment. Such a sheet is reset when it is back at its initial size, as
  the source's `Scaffold` resets it: it then follows a new `initialChildSize`, so a resting
  size that is a share of a height that changes stays right.

  ```qml
  Page {
      ListView {
          anchors.fill: parent
          model: 40
          delegate: ListTile {
              required property int index

              width: ListView.view.width
              title: qsTr("Row %1").arg(index + 1)
          }
      }

      StandardBottomSheet {
          anchors.fill: parent

          DraggableScrollableSheet {
              id: draggable

              expand: false
              initialChildSize: 0.1
              minChildSize: 0.1
              snap: true

              Item {
                  width: draggable.availableWidth
                  height: draggable.availableHeight
                  clip: true

                  ListTile {
                      width: parent.width
                      title: qsTr("Pull up")
                      onClicked: draggable.animateTo(1.0, Durations.medium2, Easings.standard)
                  }
              }
          }
      }
  }
  ```
- **DraggableScrollableSheet:** a sheet at the bottom of its room that a finger drags between
  sizes. It is the widget of that name in the framework's widgets library, which Material's
  standard bottom sheet stands on
  ([decision 0031](decisions/0031-parts-of-the-widgets-library.md)), and it draws nothing
  itself. Sizes are shares of the room's height: `initialChildSize` (0.5), `minChildSize`
  (0.25), `maxChildSize` (1.0). With `snap` the sheet goes on to a snap size when the finger
  lifts, the nearer one after a rest and the next in the finger's direction otherwise:
  the two ends and what `snapSizes` adds between them, in `snapAnimationDuration` milliseconds
  or, at 0, at 1600 px/s at least. `expand` (true): the sheet fills its room, which is its
  own box, and its child lies at the bottom of it; without it the sheet is only as high as
  its child, a share of its parent's height (its `implicitHeight`). The source's
  controller is the type itself: `size` and `pixels` say where the sheet is, `animateTo(size,
  duration, easing)` and `jumpTo(size)` move it, without a snap after them, and end a drag
  that is on its way: the finger moves nothing more until it has come down again;
  `reset()` puts it back to `initialChildSize`, which it then follows again. A handler of
  `sizeChanged()` finds the new `size`, while `pixels` and `availableHeight` are still those of
  the size before; it may call `jumpTo()`, `reset()` and `animateTo()`. A release counts as a
  fling within the limits of the source's scroll physics for `Theme.platform`: from 50 to 8000
  px/s, on iOS from 100 to 8000 and on macOS from 100 to 64000. A sheet that was dragged and
  finds itself on no snap size, after its room or its ends changed, snaps again. A finger or a
  pen drags it, and so do two fingers on a touchpad where Qt tells their begin and end, which
  is macOS; a pressed mouse and a mouse wheel do not, as in the source, so a page for a desktop
  without such a touchpad gives it a button that calls `animateTo()`. A list inside that can
  scroll keeps its own drags and its own scrolling.
  Content is its children, `width: sheet.availableWidth; height: sheet.availableHeight`.

  ```qml
  DraggableScrollableSheet {
      id: sheet

      anchors.fill: parent
      initialChildSize: 0.1
      minChildSize: 0.1
      snap: true

      Rectangle {
          width: sheet.availableWidth
          height: sheet.availableHeight
          color: Theme.colorScheme.surfaceContainerLow

          TapHandler {
              onTapped: sheet.animateTo(sheet.size < 1 ? 1 : 0.1, Durations.medium2, Easings.standard)
          }
      }
  }
  ```
- **A dialog or a sheet made when it is opened:** what is written into a `Dialog` or a
  `BottomSheet` is made with the page, as everywhere in QML; the source builds it when it
  shows it. Qt's `Loader` makes it at the first opening, which spares a page with many of them:

  ```qml
  Loader {
      id: rename

      active: false
      sourceComponent: Dialog {
          title: qsTr("Rename")
      }
  }

  TextButton {
      text: qsTr("Rename")
      onClicked: {
          rename.active = true;
          rename.item.open();
      }
  }
  ```

  `sourceComponent` has to be written: a dialog that is simply a child of the `Loader` is made
  at once. The ids inside cannot be seen from outside; `rename.item` is null before the first
  opening. It is kept after closing, with what was typed into it; `active: false` removes it.
- **Menus:** `Menu`, `MenuItem` and `MenuSeparator` are the source's popup menu: a
  surfaceContainer surface, radius 4, elevation 3, as wide as the widest shown entry
  rounded up to steps of 56 (112 to 280), 8 from the window's edges. Entries are 48 high
  with labelLarge and the theme's ink colors. It opens in 300 ms and closes in 100 + 200 ms,
  and a click beside it closes it and reaches nothing below. `PopupMenuButton` (an
  `IconButton` with `more_horiz` on Apple platforms, else `more_vert`) opens its entries
  over its own box, or under it with `position: PopupMenuButton.Under`, aligned to the
  nearer window edge. With `menuComponent: Menu { ... }` in place of children the menu is
  made when it is first opened and kept from then on; `menu` is null before. Use it where a
  page has many of these buttons, such as one in every row of a list. With `Theme.Material3Expressive`
  a menu has another form, with groups, icons and selected entries, and opens and closes by
  springs: see "Menu with Material 3 Expressive" above.
- **Submenus:** a `Menu` in a `Menu` is a submenu, as in Qt. Its entry shows its `title` and an
  arrow, `arrow_right`, turned round in a mirrored layout. It opens as soon as its entry is the
  current one, by a mouse or the arrow keys, by a click or a tap, beside the entry with its
  first entry level with it: at the other side where there is no room, and above where there is
  none below. Right, Return or a click goes into it, Left leaves it (exchanged in a mirrored
  layout), another entry closes it, and Escape or choosing an entry closes all menus that
  belong together. The keys are back at the entry, or where they were before the menu. An entry
  whose submenu is empty or disabled is disabled: a menu that gets its entries only in
  `onAboutToShow` does not open as a submenu, in a `MenuBar` or from a `MenuAnchor`. A menu higher
  than the window scrolls. This is the original's `SubmenuButton`
  (`menu_anchor.dart`); its popup menu has no submenus.
- **MenuAnchor:** a menu that opens from anything. The anchor is as large as its children and
  holds the `menu`; `open()`, `openAt(x, y)`, `close()`, `toggle()` and `isOpen` are the original's
  `MenuController`.

  ```qml
  MenuAnchor {
      id: anchor

      menu: Menu {
          MenuItem { icon.name: "edit"; action: Action { text: qsTr("Rename"); shortcut: "F2" } }
          MenuItem { text: qsTr("Hidden files"); checkable: true }

          Menu {
              title: qsTr("Move to")

              MenuItem { text: qsTr("Archive") }
          }
      }

      FilledButton { text: qsTr("Edit"); onClicked: anchor.toggle() }
  }
  ```

  The original has two kinds of menus with values of their own, and what a menu belongs to
  decides which it follows. One opened by `popup()`, `open()` or a `PopupMenuButton` is the popup menu
  above. One of a `MenuAnchor` or a `MenuBar`, with all its submenus, has the original's
  `MenuItemButton`s: 48 high, 40 with the density of a desktop, as wide as the widest needs, with
  `icon.name`, `trailingIcon` and `trailingText`, or the shortcut of the entry's action where
  there is no `trailingText` ("⌘ S" on Apple platforms, "Ctrl+S" elsewhere). A `checkable` entry
  shows a check box (`CheckboxMenuButton`), one of several by a `ButtonGroup`, an `ActionGroup` or
  `autoExclusive` a radio button (`RadioMenuButton`). Such a menu opens at once, below the start
  of its anchor, and `Menu.alignmentOffset` moves it. It is at most as large as the window less
  `Menu.reservedPadding`, 8 by default, on every side. A press beside it closes it and reaches
  what is there, unless `consumeOutsideTap` is true. It keeps free of the safe area and of the
  on-screen keyboard (`ViewInsets.bottom`), and goes with its anchor when that is scrolled.
  What has the focus in these menus and in a bar shows it until a finger or a stylus is used, and
  again after a key; on iOS and Android it starts hidden while no mouse is connected.

  `closeOnActivate: false` on a `MenuItem` leaves the menus open when the entry is chosen, as for a
  check box of which one sets several, in any menu that is not shown natively: the system closes
  those, among them a `MenuBar` on macOS unless the app sets `Qt::AA_DontUseNativeMenuBar`.
- **MenuBar:** the original's `MenuBar`: a surface with the corner radius 4 and the elevation 3 with
  an item for each `Menu` in it. A press opens a menu; while one is open, a mouse on another item
  and Left and Right open that one, around the ends. An item whose menu is empty or disabled is
  disabled. Down goes to the first entry. "&" in a title
  marks the letter that opens it with Alt on platforms where Qt has that, and is not shown. On
  macOS Qt puts the menus into the bar of the system, with its look, and nothing of this one is
  seen; an app that wants it in its window sets `Qt::AA_DontUseNativeMenuBar` before the bar is
  made.
- **SnackBar:** a short message at the bottom edge of the item it is declared in, fixed or
  floating, with an optional action and close icon. `open()` and `close()` animate as
  Material 3 does. It stays `duration` ms after entering unless `persist`, which defaults
  to true when it has an action. It takes no focus and blocks nothing outside its box.
  `paused` holds the time while it is true, and the rest runs on afterwards; `actionButton` is
  the button of the action, for a name of the app's own. With
  `Theme.Material3Expressive` it comes and goes by springs: see "SnackBar with Material 3
  Expressive" above.
- **SnackBarMessenger:** shows messages one after the other, as the original's
  `ScaffoldMessenger` does. It is declared at the root of a page or a window and takes no place
  there. `showSnackBar()` takes the properties of a `SnackBar` and returns a handle, a number;
  `closed(handle, reason)` tells when that message has gone and why
  (`SnackBarMessenger.Action`, `.Close`, `.Hide`, `.Remove`, `.Timeout`):

  ```qml
  SnackBarMessenger {
      id: messenger

      onActionPressed: handle => page.undo(handle)
  }

  // in a handler of the page
  messenger.hideCurrentSnackBar();
  messenger.showSnackBar({ content: qsTr("Track removed"), actionLabel: qsTr("Undo") });
  ```

  `hideCurrentSnackBar()` lets the one that is shown leave, `removeCurrentSnackBar()` takes it
  away at once, `clearSnackBars()` also drops the ones that wait, and `closeSnackBar(handle)`
  ends one message, shown or waiting. Every message begins with the defaults of `SnackBar`.
  `snackBar` is the bar itself, null before the first message.
- **MaterialBanner:** a message with one action or a few that stays until it is answered, at the
  top of a page. `text` wraps, `leading` is an item before it, and the children are the actions:
  one stands beside the text, more below it, side by side or, where they do not fit, below each
  other. The app gives the width and shows and hides it:

  ```qml
  MaterialBanner {
      width: parent.width
      visible: !page.dismissed
      text: qsTr("The server cannot be reached.")

      leading: Icon { name: "cloud_off" }

      TextButton { text: qsTr("Dismiss"); onClicked: page.dismissed = true }
      TextButton { text: qsTr("Try again"); onClicked: page.connect() }
  }
  ```

  Without an `elevation` it ends in a line (`dividerColor`), with one in a shadow and 10 of room.
- **LoadingIndicator:** the loading indicator of Material 3 Expressive, for a short wait: a
  shape that morphs from one shape of `MaterialShapes` to the next while it turns. Like the
  progress indicators it is on Qt's `ProgressBar`: `indeterminate: true` is the original's
  indicator without a value, and `value` with `from` and `to` is its value.

  ```qml
  LoadingIndicator { indeterminate: true }
  LoadingIndicator { contained: true; value: download.progress }
  ```

  It is 48 by 48 unless it is given a size, and the shape takes 38 of the 48 of its shorter
  side, in the middle (`indicatorItem` is that square). `contained` puts a container below
  the shape, the `background`: a circle at that size, with half circles at its ends where
  the indicator is no square. `color` is the shape's, `primary`, on a container
  `onPrimaryContainer`; `containerColor` is `primaryContainer`. Indeterminate, it goes to
  the next shape every 650 ms, by a spring (mass 1, stiffness 200, damping ratio 0.6) that
  carries it a little beyond the shape and back, with a quarter turn for each morph, and
  turns once in 4666 ms besides: the soft burst, the cookie of nine sides, the pentagon,
  the pill, the sunny, the cookie of four sides, the oval, and again. With a value it goes
  from a circle to the soft burst and turns half a turn against the clock over the range,
  so that an indicator which follows a pull can become indeterminate at 1 without a jump.
  `polygons` gives it other shapes, at least two values of `MaterialShapes`. When it
  becomes indeterminate, or gets other shapes, it begins with the first shape at the turn it
  was drawn at. The animation runs only while the indicator is indeterminate and visible,
  also of a disabled one, and goes on from where it stood. The original has one set of defaults for it,
  whatever the variant of the theme, so it is the same with `Theme.Material3` and
  `Theme.Material3Expressive`. For assistive technology it is a progress bar with its value
  and, indeterminate, an indicator; its name is `Accessible.name`, the original's
  `semanticsLabel`. Not ported: `constraints` (it has the size it is given),
  `containerShape` (an app replaces `background`), shapes that are not of `MaterialShapes`,
  and the component theme `LoadingIndicatorTheme`.
- **MaterialShape and MaterialShapes:** `MaterialShapes` names the 35 shapes of Material 3
  Expressive (`MaterialShapes.Circle`, `.Square`, `.Slanted`, `.Arch`, `.SemiCircle`,
  `.Oval`, `.Pill`, `.Triangle`, `.Arrow`, `.Fan`, `.Diamond`, `.ClamShell`, `.Pentagon`,
  `.Gem`, `.Sunny`, `.VerySunny`, `.Cookie4Sided`, `.Cookie6Sided`, `.Cookie7Sided`,
  `.Cookie9Sided`, `.Cookie12Sided`, `.Clover4Leaf`, `.Clover8Leaf`, `.Burst`,
  `.SoftBurst`, `.Boom`, `.SoftBoom`, `.Flower`, `.Puffy`, `.PuffyDiamond`, `.Ghostish`,
  `.PixelCircle`, `.PixelTriangle`, `.Bun`, `.Heart`), and `MaterialShape` is an item that
  fills one with a `color`, which has no default: what the original draws for a
  `ShapeDecoration` with a color and a `MaterialShapeBorder`.

  ```qml
  MaterialShape {
      width: 48
      height: 48
      shape: MaterialShapes.Cookie9Sided
      color: Theme.colorScheme.primaryContainer
  }
  ```

  The shape is a square of the item's shorter side in its middle; `squash`, from 0 to 1,
  gives it that much of the item's own sides. With an `endShape` the item is on the way
  between two shapes, at `progress`, 0 the shape and 1 the end shape, which an app animates
  as it likes; the morph between two shapes is made when it is first asked for, and the
  last 20 are kept. The item has the size it is given, takes no input and tells assistive
  technology nothing. For C++ code the shapes are values: `RoundedPolygon` with the
  original's ways of making one (`fromVertices()`, `circle()`, `rectangle()`, `star()`,
  `pill()`, `pillStar()`), `Morph` with `toCubics(progress)`, and
  `MaterialShapes::polygon()` (`polygon/roundedpolygon.h`, `polygon/morph.h`,
  `polygon/materialshapes.h`); every number of them is the original's, see
  [tools/polygon_reference](../tools/polygon_reference/README.md). Not ported: the `side`
  of the border, a stroke along the outline, and shapes of an app's own in QML.
- **RefreshIndicator:** pull to refresh. It lies over a list, takes no press, and brings a circle
  while the list is pulled down at its start. Let go past two thirds of the way (a sixth of the
  list's height) it asks for the refresh, and turns until the app calls `finish()`:

  ```qml
  RefreshIndicator {
      id: indicator

      anchors.fill: list
      target: list
      onRefresh: library.reload()
  }

  Connections {
      target: library

      function onReloaded() {
          indicator.finish();
      }
  }
  ```

  `show()` does the same without a finger, `status` tells where it is, and `displacement`,
  `edgeOffset`, `color`, `backgroundColor`, `strokeWidth` and `elevation` are the source's. The
  circle's name for assistive technology is `semanticsLabel`.
- **TabBarView:** the pages of a `TabBar`, its children, one for each tab. A finger swipes them
  and the bar goes with it; a tab that is chosen brings its page in 300 ms:

  ```qml
  TabBarView {
      bar: tabs
      anchors { left: parent.left; right: parent.right; top: tabs.bottom; bottom: parent.bottom }

      ArtistList { }
      Loader {
          active: TabPage.needed
          asynchronous: true
          sourceComponent: AlbumList { }
      }
  }
  ```

  The view gives the pages their size, place and `visible`; only what is seen is visible, never
  more than two pages. `TabPage.needed` tells a page when to make what is costly in it: as it
  comes into view, or before that, while nothing moves (`src/material3/tabs/tabpages.h`). It stays
  true, so a page keeps its place in its list.
- **Both with a scroller of the app's own:** by themselves they follow Qt's `Flickable`. An app
  that scrolls with the related project qt-native-extras ([decision
  0020](decisions/0020-gallery-scrolling-as-a-build-setting.md)) binds what its scrollers
  tell; the style does not depend on it:

  ```qml
  ListView {
      id: list

      PlatformScroller {
          id: scroller

          target: list
          pressThrough: true
          stretchAtStart: indicator.allowsStretch
      }
  }

  RefreshIndicator {
      id: indicator

      anchors.fill: list
      target: list
      dragDistance: scroller.dragDistance
      dragging: scroller.dragging
      scrolling: scroller.scrolling
  }
  ```

  ```qml
  PageScroller {
      id: pages

      anchors.fill: parent
      target: view.flickable

      TabBarView {
          id: view

          anchors.fill: parent
          bar: tabs
          dragging: pages.dragging
          moving: pages.moving
          onPagesTaken: pages.goTo(tabs.currentIndex, 0)
      }
  }
  ```

  Another scroller does the same: it sets the Flickable's `interactive` to false, writes its
  `contentY` or `contentX`, and tells these values as the two files say.
- **AppBar:** the bar at the top of a page, for `ApplicationWindow.header` or `Page.header`:
  `toolbarHeight` high, 56 by default (with the window's top inset above it while `primary`;
  the leading slot stays 56 wide and the title and actions stay in its vertical middle; what
  reaches beyond the toolbar is cut, neither drawn nor taking taps, as the original's
  `ClipRect`; a negative height is 0), a `title` in titleLarge (or `titleContent`), a
  `leading` item and `actions` as
  its children. With `canPop: true` (the app's route state) and no `leading` it shows a
  `BackButton`, or a `CloseButton` with `fullscreenDialog: true`, and emits
  `backRequested()`. The title is centered on iOS and macOS with fewer than two actions.
  `scrolledUnder`, or a `scrollTarget` Flickable that is scrolled, tints the bar. Icon
  buttons in it get the bar's icon colors unless they have their own.
- **SliverAppBar:** an `AppBar` that belongs to a list: it gets lower, goes away and comes back
  as the list scrolls. `variant` is the original's constructor: `SliverAppBar.Small` (the
  default, 56 high, goes away with the list), `Medium` and `Large` (`SliverAppBar.medium` and
  `.large`: 112 and 152 high with the title in a line of its own, collapsing to a toolbar of 64
  that stays):

  ```qml
  Page {
      ListView {
          id: list

          anchors.fill: parent
          model: songs
      }

      SliverAppBar {
          variant: SliverAppBar.Large
          title: qsTr("Songs")
          scrollTarget: list
      }
  }
  ```

  QML has no slivers. The bar takes the top margin of its `scrollTarget`, lies over the list and
  goes into an item over it, so that scrolling moves the content by as much as it makes the bar
  lower,
  and a drag that begins on the bar scrolls the list. So the list is as high as the page, the bar
  is no `header` of a page or a window, the list's `topMargin` is the bar's, and the bar has
  neither anchors nor a place or a height from the app. A bar above the list that took its height
  from it would move the content twice. A `RefreshIndicator` over such a list begins below the bar
  with `edgeOffset: bar.height`.

  `expandedHeight`, `collapsedHeight` and `toolbarHeight` set the heights. The window's top
  inset is added to them while `primary`, but not to the `collapsedHeight` of `Medium` and `Large`,
  as in the original. `pinned`: the collapsed bar stays. `floating`: it
  comes back as soon as the user scrolls back; with `snap` it comes and goes whole, in 200 ms, and
  a finger that has rested for more than 40 ms before its lift does not fling the list.
  `stretch`: it gets higher while the list is pulled over its start, and `stretchTriggered()` is
  emitted at `stretchTriggerOffset`, 100. `forceElevated`: it always looks as if content were under
  it. For a scroller that moves the content by itself, bind `scrolling`; only `floating` and `snap`
  read it.
- **FlexibleSpaceBar:** what expands and collapses behind the toolbar of a `SliverAppBar`, its
  `flexibleSpace`: a `title` that is `expandedTitleScale` (1.5) times as large while the bar is
  expanded, and a `background` that goes up by a quarter of the way and fades out:

  ```qml
  SliverAppBar {
      scrollTarget: list
      pinned: true
      stretch: true
      expandedHeight: 200
      flexibleSpace: FlexibleSpaceBar {
          title: qsTr("Album")
          background: Image { source: "cover.png"; fillMode: Image.PreserveAspectCrop }
      }
  }
  ```

  `collapseMode` is `FlexibleSpaceBar.Parallax`, `Pin` or `None`; `stretchModes` holds
  `ZoomBackground` and `FadeTitle`. The bar gives it its `settings`, a `FlexibleSpaceBarSettings`
  with the bar's extents; one that lies deeper in the flexible space is given
  `settings: bar.settings` by the app.
- **BottomAppBar:** the bar at the bottom of a page, for `ApplicationWindow.footer` or
  `Page.footer`, or placed by the app: 80 high (`barHeight`), in `surfaceContainer`
  (`color`), with whatever the app puts in. While `primary` the window's insets at the
  bottom and the sides are added around that. The content's box is 12 and 16 further in
  (`verticalContentPadding`, `horizontalContentPadding`); an item with
  `anchors.fill: parent` fills it:

  ```qml
  footer: BottomAppBar {
      RowLayout {
          anchors.fill: parent

          IconButton { icon.name: "menu"; text: qsTr("Menu") }
          IconButton { icon.name: "search"; text: qsTr("Search") }
      }
  }
  ```

- **NavigationBar:** the bar of an app's main destinations at the bottom, for
  `ApplicationWindow.footer` or `Page.footer`, a `TabBar` of `NavigationDestination`s: 80 high
  (`barHeight`), in `surfaceContainer` (`backgroundColor`), every destination as wide as the
  others with its icon (`icon.name`, `selectedIcon` while chosen) in the middle of a stadium
  indicator (`indicatorColor`) and its label (`text`) below it. `currentIndex` is the chosen
  one; a tap, Space, Return or Enter chooses, the arrow keys move the focus. The indicator
  grows in from the middle in 500 ms. With Material 3 Expressive (origin of the springs:
  Compose Material 3, `NavigationBar.kt`) it grows by the fast spatial spring, a little
  beyond its width with the expressive scheme, and fades in and out by the default effects
  spring, by which the colors of the icon and the label change too, where the original's
  change at once; with `NavigationBar.OnlyShowSelected` the icon and the label move by the
  spatial spring and the label fades by the effects spring. `labelBehavior` shows all labels
  (`NavigationBar.AlwaysShow`), none (`NavigationBar.AlwaysHide`) or the chosen one's
  (`NavigationBar.OnlyShowSelected`). Each destination has the label as its `tooltip`. While
  `primary` the window's insets at the bottom and the sides are added around the bar, as with
  `BottomAppBar`:

  ```qml
  footer: NavigationBar {
      id: bar

      NavigationDestination { text: qsTr("Songs"); icon.name: "library_music" }
      NavigationDestination { text: qsTr("Search"); icon.name: "search" }
      NavigationDestination { text: qsTr("Queue"); icon.name: "queue_music" }
  }
  ```

- **NavigationDrawer:** the drawer of an app's destinations, a `Drawer` whose children are a
  list that scrolls: `NavigationDrawerDestination`s, also those of a `Repeater`, and between
  them what an app likes, a headline or a `Divider`. `selectedIndex` is the chosen
  destination, counted without the other children, -1 is none. A tap, Space, Return or Enter
  tells `destinationSelected(index)` and changes nothing itself: the app sets `selectedIndex`,
  and closes the drawer if it wants to. The up and down arrow keys move the focus. `header`
  and `footer` stay above and below the list. A destination is 56 high, with its icon
  (`icon.name`, `selectedIcon` while chosen) and its label (`text`) over a stadium indicator
  as wide as the drawer less `tilePadding`, at most 336, which grows in from the middle in
  500 ms (`indicatorColor`); `backgroundColor` is laid behind its whole row. It opens as every
  `Drawer`, with Material 3 Expressive by springs; the indicator has no form of that level:

  ```qml
  NavigationDrawer {
      id: menu

      onDestinationSelected: index => menu.selectedIndex = index

      NavigationDrawerDestination { text: qsTr("Songs"); icon.name: "library_music" }
      NavigationDrawerDestination { text: qsTr("Search"); icon.name: "search" }
      Divider { width: parent.width; indent: 28; endIndent: 28 }
      NavigationDrawerDestination { text: qsTr("Settings"); icon.name: "settings" }
  }
  ```

- **NavigationRail:** the rail of an app's main destinations at its side, for a window that is
  wider than high, with `NavigationRailDestination`s as its children or those of a `Repeater`: 80
  wide (`minWidth`), in `surface` (`backgroundColor`), its destinations one below the other,
  each with its icon (`icon.name`, `selectedIcon` while chosen) in the middle of a stadium
  indicator of 56 x 32 (`indicatorColor`, `useIndicator`). `currentIndex` is the chosen one, -1
  is none; a tap, Space, Return or Enter chooses, the up and down arrow keys move the focus.
  `labelType` shows no labels (`NavigationRail.None`, the default), the chosen one's
  (`NavigationRail.Selected`) or all (`NavigationRail.All`) below the icons. `extended` makes
  the rail `minExtendedWidth` wide, 256, in 200 ms and shows the labels (`text`) beside the
  icons; `extendedProgress` goes from 0 to 1 with it, for what an app moves along. `leading` and
  `trailing` are two items above and below the destinations: `leadingAtTop` and
  `trailingAtBottom` say whether they stay at the rail's ends or go with the destinations, which
  `groupAlignment` places from the top (-1) to the bottom (1) and `mainAxisAlignment` spreads.
  With `scrollable` what has no room scrolls (`flickable`, for a `ScrollBar`). After a model only
  moved rows, call `forceLayout()`. A destination has the label as its name for
  assistive technology also where it is not shown; there is no tooltip. While `primary` the
  window's insets at the top, the bottom and the rail's side are added around it; below an app
  bar it has `topPadding: 0`. The indicator, and with Material 3 Expressive its springs, are as
  with `NavigationBar` (origin: Compose Material 3, `NavigationRail.kt`), in 200 ms; with
  `NavigationRail.Selected` the label opens by the spatial spring and fades by the effects
  spring. The way between the two widths is the original's in both levels:

  ```qml
  RowLayout {
      anchors.fill: parent
      spacing: 0

      NavigationRail {
          id: rail

          Layout.fillHeight: true
          leading: IconButton {
              icon.name: "menu"
              text: qsTr("Menu")
              onClicked: rail.extended = !rail.extended
          }

          NavigationRailDestination { text: qsTr("Songs"); icon.name: "library_music" }
          NavigationRailDestination { text: qsTr("Search"); icon.name: "search" }
      }

      StackLayout { currentIndex: rail.currentIndex }
  }
  ```

- **Tooltip:** declared in the item it explains (its `target`), with a `message`. A mouse
  shows it at once while it rests on the target and hides it 100 ms after it left
  (`waitDuration`, `exitDuration`); a finger shows it by a long press of 500 ms that does
  not click the button below, and it stays 1.5 s after the finger is lifted
  (`showDuration`); `triggerMode: Tooltip.Tap` shows it by a tap, `Tooltip.Manual` only by
  the mouse or `open()`. A press anywhere hides it (`enableTapToDismiss`), Escape hides
  every tooltip when nothing with the focus takes the key, and a mouse shows one at a
  time. It lies 24 below the target's center, above where there is no room, 10 from the
  window's edges, takes no pointer, and fades in in 150 ms and out in 75 ms. The message
  is the target's `Accessible.description` unless `excludeFromSemantics`. Qt's attached
  `ToolTip` is not styled and stays Qt's. `IconButton`, `FloatingActionButton`,
  `PopupMenuButton` ("Show menu"
  by default), `BackButton` ("Back"), `CloseButton` ("Close"), `ButtonSegment`, `FilterChip`,
  `ActionChip`, `ChoiceChip`, `InputChip` and
  `NavigationDestination` (its label by default, 42 above it) have a `tooltip` property that
  shows one. With
  `Theme.Material3Expressive` it fades by a spring: see "Tooltip with Material 3 Expressive"
  above.
  Below an item with `Theme.tooltips: false` no mouse and no finger shows one, a long press
  is the button's, and the message stays the description (see [Theme](using.md#theme)).
- Popups (dialogs, menus, snack bars, tooltips) take the theme of the item they are
  declared in, see [Theme](using.md#theme).
- Accessibility comes from Qt's templates: a button has the role of a button and its
  `text` as its name (an `IconButton` draws no text: its `text`, or else its `tooltip`,
  is the name, and a tooltip beside a text is the description), a
  checkable `IconButton` is a button that is selected while checked, a segment of a
  `SegmentedButton` a button that is selected while its segment is (and, except on iOS,
  checked, since Qt tells the other platforms only that), named by its label or, without
  one, its `tooltip`, a `FilterChip`, a `ChoiceChip` and an `InputChip` a button that is
  selected while it is `checked`, told
  in the same way, with its `tooltip` as description, or as name while it has no text (the
  delete button of a chip that can be deleted is a button of its own inside it, named by
  `deleteButtonTooltipMessage`, or "Delete" where that is empty), an `ActionChip` a plain
  button, a `Chip` and an `InputChip` that is not `interactive` a text, a
  `TabButton` and a
  `NavigationDestination` the role of a tab that is selected in the same way and can be
  pressed, with "Tab 1 of 3" as the description, as has a `NavigationRailDestination`, a `RadioButton` and a `RadioListTile`
  the role of a radio button that is checked or not, also where the app's model chooses, the
  header of a step of a `Stepper` a button named by its number (or "!"), its label and its title,
  with the subtitle as description, the
  days of a `CalendarDatePicker` buttons named by their number, the full date and "Today", the
  years of it and of a `YearPicker` buttons named by their number, both selected or not, and its
  title a button "Select year" with the month in its name (a new month and a new choice are
  announced), the
  hour and the minute of a `TimePicker` spin boxes "Select hours" and "Select minutes" whose
  value goes up and down round and round, in a group named by the time, its AM and PM buttons of
  which one is selected (the dial is not told, as in the original), the
  options of an `Autocomplete` buttons named by their text, of which the highlighted one is
  selected (that there are options, or none any more, is announced), the
  field of a `DropdownMenu` that takes no typing a button named by its label and its text, with
  "Expanded" or "Collapsed" as description on iOS, the
  parts of a `DataTable` a table with column headers, rows and cells, where a heading that sorts can
  be pressed and a row that reacts has a button named by its cells, the
  choice of the rows per page of a `PaginatedDataTable` a button with a menu, named by the number,
  with "Rows per page:" as description, the
  header of an `ExpansionTile` a button whose description says "Expanded" or "Collapsed", the
  arrow of an `ExpansionPanel` a button "Expand" or "Collapse", or with `canTapOnHeader` its
  header one button named after the header item, or the texts in it, with that text as
  description, any
  other tile has the role
  of a list item with its title as name (an `ItemDelegate` its `text`, selected while
  `highlighted`), a progress indicator the role of a progress bar
  with its value (an indeterminate one has none), a divider the role of a separator.
  The rows of a `ReorderableListView` are what the delegate is; for a move without a drag an app
  offers `moveToStart(index)`, `moveBefore(index)`, `moveAfter(index)` and `moveToEnd(index)`, in a
  menu of the row or on keys.
  Apps can set `Accessible.name` and `Accessible.description` on these.
  Dialogs are the exception: a dialog's name is its `title` and cannot be replaced, and
  its content is read as a text of its own after the title (see
  [Known differences](known-differences.md#known-differences-from-the-original)).

### Controls that are not ported yet

The style's `qmldir` names no fallback style, so the app chooses one at run time. Without
a choice, a control this project has not ported is Qt's Basic one. An app that wants
Qt's Material style for those sets it as the fallback:

```cpp
QQuickStyle::setStyle("Material3");
QQuickStyle::setFallbackStyle("Material");
```

- Such controls take their colors from Qt's attached type `Material`
  (`Material.theme`, `Material.accent`, ...), not from `Theme`. The app sets both until
  the controls it uses are ported.
- With a static Qt (iOS), the app's QML has to import `QtQuick.Controls.Material`
  somewhere, so that the plugin of Qt's Material style is linked.

### Components from another origin

A component of Material 3 that Flutter's Material library does not have comes from
Material's library for Android views, material-components-android, or, where that has none
either, from the specification's own numbers
([decision 0025](decisions/0025-parts-the-source-lacks.md)). It is tested against the
numbers of its origin, which its files name with file and line; it has no picture of an
original to be compared with, so a wrong reading of the origin shows only in those tests and
in use. Its page in the gallery has no counterpart in the counter gallery, which lists it
as not in the original.

A component of Material 3 Expressive that the original does not have comes from Material's
library for Jetpack Compose, Compose Material 3
([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)), in the same
way: each value with its file and line, tests against the numbers of the origin, a page of
the gallery that the counter gallery lists as not in the original. Its motion is compared
with the running original once its scenes are recorded
([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)).

| Component | Origin |
|---|---|
| `MaterialButtonGroup`, `ButtonGroupItem` | Compose Material 3 (its `ButtonGroup` with `ButtonGroupDefaults` and `ButtonGroupScope`, the shape state of its `ToggleButton`), with the corner sizes of Compose Foundation; a component of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); versions in `cmake/SourcePin.cmake` |
| `SplitButton` | Compose Material 3 (its `SplitButtonLayout` and the leading and trailing buttons of `SplitButtonDefaults`, with the colors and elevations of its `ButtonDefaults`, the shape state of its buttons and the optical centering of their content), with the corner sizes of Compose Foundation; a component of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); versions in `cmake/SourcePin.cmake` |
| `LinearWavyProgressIndicator`, `CircularWavyProgressIndicator` | Compose Material 3 (its functions of those names with `WavyProgressIndicatorDefaults`, the nodes and drawing caches that draw them, the animation specs of its progress indicators), with the tween, the keyframes and the cubic easing of Compose Animation Core; the star and the circle of the circular one are made by the style's shapes of Material 3 Expressive, the original's; components of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); versions in `cmake/SourcePin.cmake` |
| `FloatingActionButtonMenu`, `FloatingActionButtonMenuItem`, `ToggleFloatingActionButton` | Compose Material 3 (its functions of those names with `ToggleFloatingActionButtonDefaults`, the clipping of its `Surface`), with what an animation of whole numbers by a spring with a visibility threshold is in Compose Animation Core; components of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); versions in `cmake/SourcePin.cmake` |
| `HorizontalFloatingToolbar`, `VerticalFloatingToolbar`, `FloatingToolbarFloatingActionButton`, `FloatingToolbarVerticalNestedScroll` | Compose Material 3 (its functions of the first two names, without and with a floating action button, with `FloatingToolbarDefaults`, its two floating action buttons and its modifier `floatingToolbarVerticalNestedScroll` among them, and the tokens of the floating toolbar), with what an `AnimatedVisibility` of Compose Animation does with a content that comes and goes; components of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); versions in `cmake/SourcePin.cmake` |
| `FlexibleBottomAppBar` | Compose Material 3 (its function of that name with the flexible defaults of `BottomAppBarDefaults` and the tokens of the docked toolbar); a component of Material 3 Expressive that the original does not have ([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)); version in `cmake/SourcePin.cmake` |
| `SwipeableListItem`, `ListItemRevealLayout` | material-components-android (its `ListItemLayout`, `ListItemCardView` and `ListItemRevealLayout`), with AndroidX customview (`ViewDragHelper`) and numbers of the Android framework; versions in `cmake/SourcePin.cmake` |
| `SideSheet` | material-components-android (its `SideSheetBehavior`, `SideSheetDialog` and their resources), with AndroidX customview (`ViewDragHelper`) and the fling velocities of the Android framework; the slops of the drag and the space between the actions from Flutter's framework and Material library; the layout inside the sheet from m3.material.io/components/side-sheets (read 2026-12-19); versions in `cmake/SourcePin.cmake` |

#### Swipeable list item

A row whose content is swiped sideways to reveal buttons
(`src/material3/swipeablelistitem/SwipeableListItem.qml`). The app gives the content, any item
(a `ListTile` here), and the buttons of each side in a `ListItemRevealLayout`; the row moves
the content, lays out and scales the buttons, fades the content toward a full swipe and slides
to the state at the release. The buttons are the style's own, an `IconButton` here. The sizes
below, 64 wide, 2 at each side, are those of the original's catalog sample, not of the
component. The layout gives each button its height and place: 4 from the row's top and
bottom, as the original's icon buttons keep those insets (60 high in a row 68 high); a height
an app gives is replaced. A button is drawn as wide and as high as the layout makes it, as the
original's theme gives its buttons no insets at the sides: an `IconButton` of the default width
where tap targets are padded (Android, iOS) is drawn 48 wide, not with the 40 wide container
in the middle of its tap target that it has elsewhere. An `IconButton` takes the icon size 20
of the original's icon buttons, unless the app gave it a size other than its default (24, and
with Material 3 Expressive the size of its `sizeVariant`). Under Material 3 Expressive a button
of the default size keeps these measures, and one with another `sizeVariant` or
`iconButtonWidth` has those of that level: see "IconButton with Material 3 Expressive" above.

```qml
import QtQuick
import QtQuick.Layouts
import Material3

ListView {
    model: tracks
    delegate: SwipeableListItem {
        id: row

        required property string title

        width: ListView.view.width
        onSwipeStateChanged: {
            if (row.swipeState === SwipeableListItem.SwipePrimaryAction) {
                playNext(row.title)
                // never leave a row fully swiped: close it, or remove it from the model
                row.setSwipeState(SwipeableListItem.Closed, null, true)
            }
        }

        swipeableItem: ListTile { title: row.title; onClicked: play(row.title) }
        // each button with a text: its name for assistive technology
        // revealed by a swipe toward the end, to the right without LayoutMirroring
        startRevealLayout: ListItemRevealLayout {
            primaryActionSwipeMode: ListItemRevealLayout.Indirect

            // the primary action: the first button of the start side
            IconButton {
                implicitWidth: 64
                Layout.leftMargin: 2; Layout.rightMargin: 2
                variant: IconButton.Filled; icon.name: "playlist_play"
                text: qsTr("Play next")
                onClicked: playNext(row.title)
            }
            IconButton {
                implicitWidth: 64
                Layout.leftMargin: 2; Layout.rightMargin: 2
                variant: IconButton.FilledTonal; icon.name: "queue_music"
                text: qsTr("Add to queue")
                onClicked: addToQueue(row.title)
            }
        }
        endRevealLayout: ListItemRevealLayout {
            // the default: no full swipe on this side
            primaryActionSwipeMode: ListItemRevealLayout.Disabled

            IconButton {
                implicitWidth: 64
                Layout.leftMargin: 2; Layout.rightMargin: 2
                variant: IconButton.FilledTonal; icon.name: "playlist_add"
                text: qsTr("Add to playlist")
                onClicked: addToPlaylist(row.title)
            }
        }
    }
}
```

- `primaryActionSwipeMode`: `Disabled` stops the content 16 past the buttons; `Indirect` stops
  it at the buttons first, and a second swipe, or a slow one past the middle toward the full
  width, is the primary action; `Direct` goes to the primary action with a fast swipe at once,
  for a side with one button. The primary button is the first of the start side and the last
  of the end side.
- `swipeState` is `Closed`, `Dragging`, `Settling`, `Open` or `SwipePrimaryAction`;
  `swipeStateChanged()` comes with each change, `activeRevealLayout` says which side is
  revealed. A handler of `swipeStateChanged()` may call `setSwipeState()`, as the example does:
  the call waits until every handler has been told of the change and runs right after it (of
  several such calls in one handler round, the last one). A row that goes from `Open` on one
  side to `Open` on the other tells no change of the state, only of `activeRevealLayout`.
- A side that is gone while it is open closes the row at once, to `Closed`: its layout
  removed, its last button hidden, or the other side's in its place after a change of
  `LayoutMirroring`. After a slide, and when the row's width or the side's buttons change, an
  open row rests at the side's width as it is then.
- A side that is not revealed is invisible: its buttons are not drawn, take no press, and are
  not in the Tab chain; Qt tells assistive technology that their elements are invisible, which
  Qt's bridges for macOS and iOS leave out (other platforms are not tested). The app sets
  nothing on its buttons for that. When a side closes while one of its buttons has the keyboard
  focus, the focus goes to the content; opening a side moves no focus.
- At the full swipe (`SwipePrimaryAction`) the content, faded out, is disabled: it takes no
  press, is not in the Tab chain, and assistive technology finds it invisible.
- The row clips what is in it: the content moved out of it is neither drawn nor pressed there,
  as Android's views clip their children by default.
- The content's container, `surface` while the row is not closed, moves with the content above
  the buttons, as the original's card lies above its reveal layouts: a side is never narrower
  than its buttons at their minimum of 6, and the part wider than the gap lies under the
  container, also below a content that draws nothing. `containerItem` is that container, for
  measuring and tests; the row has no `background`.
- A slide moves the content by whole device pixels, as the original's drag helper does: the
  side is gone in the frame the content arrives, not after the slide's last fractions of a
  pixel. A drag follows the pointer unrounded.
- The slides to `Closed` and to `SwipePrimaryAction` end, and the state is stable, in the
  frame the content arrives on its last pixel, as the original's drag helper stops once it is
  close enough. Such a slide has the drag helper's nominal time
  T = min(600, (|dx| / dragRange + 1) * 256) ms, in whole milliseconds (dragRange: the sum over
  the sides with a layout of its intrinsic width plus 16), along the quintic curve
  1 - (1 - t / T)^5. The content is at the curve's place rounded to whole device pixels, and the
  slide ends in the first frame in which that is the end's pixel: the way left,
  |dx| * (1 - t / T)^5, is below half a device pixel, from t = T * (1 - (2 * dpr * |dx|)^(-1/5))
  on. That is about 0.67 T for 136 at a device pixel ratio of 1 (272 of 403 ms), about 0.74 T
  for 400 at 1 (443 of 600 ms) and about 0.74 T for 136 at 3. A tap then reaches the content of
  a closed row. The slide to `Open` goes beyond the open position before it rests and keeps its
  full 350 ms: the row is `Settling` until then.
- `openOvershoot`, true by default, is the slide to `Open` along the original's curve
  (LIL:130-132), which passes the open position by 9.2 % of the way. False slides to `Open`
  over the same 350 ms with Material 3's legacy decelerate easing (Android's LinearOutSlowIn),
  without passing the open position, and ends, `Open`, in the frame the content arrives on its
  last pixel, as the slides to `Closed` do. The slides to `Closed` and to `SwipePrimaryAction`
  stay as they are.
- `setSwipeState(state, layout, animate)` goes to a state. It is also the way to reveal a side
  from the keyboard or for an assistive tool: an action of the app calls it. The row has no
  keys of its own, as the original has none.
- A mouse swipes once it went more than 8 pixels sideways, the original's touch slop, and more
  sideways than up or down by then: a click with a little jitter stays a click, and a mouse's
  drag of a list stays the list's. A wheel or a touchpad's sideways scroll does not swipe: the
  original has no such input, and nothing is ported for it.
- A `Switch` or a `Slider` in the content keeps its sideways drag, with a finger and with a
  mouse: it keeps the press before the row's distance is reached. A drag beside it swipes the
  row.
- A finger keeps the row only once it went 18 pixels sideways; a slanted move, or one that
  turns up or down before that, is the list's, which then scrolls. From the start of the swipe
  on, the row keeps the touch (`keepTouchGrab`). Inside a list scrolled by a scroller that
  holds presses before it lets an item have them, the app marks the row so that its press goes
  through at once (in the native toolkit qt-native-extras: `PlatformScroller.pressAtOnce`); the
  style needs no type of a toolkit for it. A swipe that begins inside a page navigator's back
  strip at the window's edge is the back swipe, not the row's.
- A finger's press reaches the content after 100 ms, as an Android view inside a scrolling list
  shows its press only after the tap timeout: until then the row holds it (and the touch's grab,
  which a list can still take), then gives it to the window again, which delivers it as ever. A
  lift before is a tap all the same, the press and the release at once; a swipe, a list's scroll
  or a canceled touch before the 100 ms drops it, and the content never shows pressed. A finger
  that goes more than 18 pixels before then in a direction the row does not take (more up or
  down than sideways, or any way on a row that cannot be swiped) is handed on; one that goes at
  least as much sideways stays held until it is more than 18 sideways, the row's swipe, or
  turns, and taps nothing. Handed on, the press goes to the window again past the row's content,
  which never shows pressed, so that the handlers behind and around the row have it and the
  moves after it (a bottom sheet's drag, an app's DragHandler). The press given again is not
  spontaneous (`QEvent::spontaneous()` is false) and carries the finger's press's timestamp, 100
  ms old by then: an event filter of the window or of the application tells it from a finger's
  press by that, and one that skips such events sees each press once (at a lift before the
  timeout the release too is given again, not spontaneous). A press that is itself not
  spontaneous, one that a scroller around held and gives again, is not held a second time. A
  mouse's press reaches the content at once. A press on a `Slider` or on the switch of a
  `Switch` or a `SwitchListTile` in the content reaches it at once too: such a control waits
  with its pressed look itself and keeps its drag; a press on a `SwitchListTile`'s title waits.
  A row inside a scroller that hands its press over at once (`pressAtOnce`) has the press at
  once; only its content waits. A tooltip's long press on a control in the content counts from
  the finger's press, as an Android view's long press counts from the real press: it shows 500
  ms after it, takes the press, and the lift clicks nothing. `tapTimeout` sets the time a
  finger's press is held, in milliseconds: its default of 100 is the original's tap timeout
  (ViewConfiguration.java:132, TAP_TIMEOUT), and an app may lengthen it (in a scrolling list,
  for example); the 100 ms above are then its value. The tooltip's long press counts from the
  finger's press whatever it is.

Known differences from the original:

- **Slop:** a finger's swipe begins after the style's 18 pixels, the distance after which
  `Switch` and `Slider` begin their drags and which agrees with the scrollers around the row,
  not after the Android framework's touch slop of 8 dp, which only a mouse has here
  (`swipearea.h`).
- **Velocity:** the velocity at the release is Android's `VelocityTracker`'s, as the original's
  drag helper reads it: the least-squares fit of degree 2 over the places along the row of the
  last 100 ms of the drag (at most 20 events), by the events' own times, none when the pointer
  stood still more than 40 ms before the lift. It is in logical pixels a second, the tracker's
  in device pixels; Qt's own estimate is not used. Below 50 it counts as 0 and it is at most
  8000 a second, the framework's fling limits. The library's threshold of 500 is device pixels
  a second on Android, not scaled by the density; the port takes it at the density 3.0 of the
  emulator it was compared with, 500 / 3, about 167 logical pixels a second (`swipemotion.h`,
  decision 0025). On other densities the original's threshold in dp varies with the screen;
  this one is fixed.
  Where Qt Quick merges the moves of a frame (its touch compression), the tracker gets one
  sample a frame, that of the last merged event; Android's tracker also adds the historical
  samples of a batched event.
- **Pressed delay:** the row holds a finger's press also outside a list, where the original's
  view asks its parents whether one of them scrolls; rows are made for lists. The press is held
  from the item, not only its pressed look as on Android, so the item's own handlers wait too;
  it is given again only when the window had it as an event of its own, of one finger alone;
  any other press reaches the content at once (`swipearea.h`). Pointer handlers behind the row
  have the press only when it is given again, after the 100 ms or when the finger strays: a
  sideways move that the row takes as its drag is the row's, where a handler with the same
  distance (a side sheet's drag) would otherwise have competed for it. A `TapHandler` in the
  content that had the finger's first press (one with a `margin` on a small item) may stay
  pressed after the press is given again, as it does not take its grab back; Qt's own handlers
  of the style (a tooltip's `PointHandler`) take it back.
- **Pressed duration:** Android keeps a quickly tapped view pressed for 64 ms after the lift
  (core/java/android/view/ViewConfiguration.java:75, PRESSED_STATE_DURATION; View.java:18135-18144,
  18339-18341). Here the press and the release of a tap lifted before the 100 ms come at once: Qt
  drops the finger's point at its lift, so nothing of it can reach the content later, and a
  release held back would leave the content's press canceled by Qt's end of the touch. The
  style's controls show a press and a release in one moment as the source's ink does: the ripple
  starts and runs out whole (`tests/auto/ink/tst_shorttap.cpp`).
- **Button edges:** the original floors each child, margin and gap to device pixels and leaves
  the remainder between the last child and the content; here the boundaries are snapped
  cumulatively so the strip always ends at the content. The layout is laid out at the
  content's place on whole device pixels of its screen: each child's left edge is where the
  original's sizes put it, rounded; each gap, and the room at each end, is its own size,
  rounded, and grows only where the edge beside it does; the last child ends before the room
  after it, at the content. No edge, gap or room goes back while the content moves on, up to
  the open place and its overshoot nothing steps by more than a device pixel while the content
  moves by one, and beyond it nothing steps by more than its rate toward the full swipe times
  a device pixel, plus one. At rest, closed, open and fully swiped, with sizes in whole logical
  pixels, the places are the original's (`swipemotion.h`). During a drag the strip lies on the
  device-pixel grid only when the offset does: a drag follows the pointer unrounded, and the
  strip ends at the content's place rounded, within half a device pixel of it. On a phone the
  offset arrives in device pixels (thirds of a point at 3x), so the strip is on the grid there.
- **Full swipe from the zone's end:** the original lays its children out by their share up to
  E, the intrinsic width plus the overshoot of 16 (ListItemRevealLayout.java:326-341), and
  beyond E (:129-132) lerps from the children's own widths with the progress
  (revealed - intrinsic) / (full - intrinsic): the primary child toward the rest of the
  content, the others toward 6 and their icons toward 1 - progress (:250-312). Its places jump
  at E: with two buttons 64 wide, 2 at each side, on a row 430 wide, at 152 the primary button
  goes from 71.5 to 83.2 wide and the other from 71.5 to 60.8, its icon's alpha from 255 to
  241, while the content moves by a device pixel. Here every child goes linearly from its
  width at E, as the share lays it out there (the last child to the content less the room
  after it), to the original's full swipe, with the progress (revealed - E) / (full - E):
  the primary child to the rest, the others to 6, their icons from 1 to 0; margins and
  paddings stay as they are. The full swipe is the original's. In that example the primary
  button grows by about 1.24 per unit the content moves (the original 1.20) and the other
  shrinks by about 0.24 (the original 0.20) (`swipemotion.h`).
- **No margins:** Qt's items have none, so the content's and the reveal layouts' own margins
  of the original are 0. A button's `Layout.leftMargin` and `Layout.rightMargin` stand for the
  margins of a child of the original's reveal layout (`ListItemRevealLayout.qml`).
- **Hidden buttons:** which buttons count is said by their `visible` while their side is
  revealed. A closed side is invisible, which makes its buttons invisible too, so a button that
  an app hides or shows while its side is closed counts as it did until the side is revealed
  again, and before a side was ever revealed all its buttons count
  (`ListItemRevealLayout.qml`).
- **Icons that fade** are those of `IconButton` children; the original fades the icons of
  every `MaterialButton`.
- **A drag that is taken away** (a popup, the window) is released here without a velocity,
  this project's choice: the original's source says nothing of where the content goes then.
- **Assistive technology:** the original makes each enabled, visible button with a content
  description a custom action of the content, labelled with it. Qt Quick's `Accessible` has no
  custom actions, only its fixed ones (press, toggle, increase, ...), so the buttons are
  reachable only while their side is revealed, as buttons of their own. The specification
  says: "Swipeable list items should include alternative ways to access hidden actions, such
  as a more icon." (m3.material.io/components/lists, the guidelines tab, read 2026-12-19). An
  app must offer the actions in another way too, a menu of the row for example.
- Not ported yet: the card's shapes by its place in a group (single, first, middle, last;
  16 when pressed, focused or checked), which the plain Material 3 theme of the original
  gives; the content's container is square. Not ported: the card's checked and selected
  color, secondaryContainer: the row is not checkable.

#### Side sheet

A surface at a side edge, 256 wide (`width`, at most 400), in one of the
library's forms. The standard sheet (`modal: false`, the default) is an item of the page at
the side edge of its parent, as high as the parent, in `surface` without elevation; it
starts hidden. With `coplanar` the page shrinks beside it: the sheet gives the room it
takes as `coplanarMargin`, frame by frame, and the body binds its margin at the sheet's side
to it. `modal: true` shows it over the window, above a 32 % scrim, in
`surfaceContainerLow` at the elevation 1 with the corners 16 on its inner side; a tap
outside and Escape close it (`closePolicy`), it has the focus while it is open and gives
it back when it closes. `detached` keeps it 16 from every side with all corners 16.
`sheetEdge` is `SideSheet.EndEdge` (the default: right, and left in a mirrored layout),
`StartEdge`, `LeftEdge` or `RightEdge`. `open()` and `close()` move it, `opened()` and
`closed()` say when it got there, `sheetState` is `SideSheet.Hidden`, `Expanded`,
`Dragging` or `Settling` and `progress` its share of the way. The modal sheet slides in
and out in 275 ms along the emphasized curve, the standard one as Android's drag helper
slides (512 ms for the whole way, along a quintic ease-out). It can be dragged toward its
edge (`draggable`) and goes on to the nearer state, or away with a fast swipe. The scrim
follows the sheet. `headline` gives it a header with the headline and a close button
(`showBackButton` adds a back button that emits `backClicked()`), `actions` a bar of
buttons at its bottom; the content is its children, `width: sheet.availableWidth`:

```qml
SideSheet {
    id: filters

    headline: qsTr("Filters")
    modal: true
    actions: [
        FilledButton { text: qsTr("Apply"); onClicked: filters.close() }
    ]

    ColumnLayout {
        width: filters.availableWidth

        CheckboxListTile { Layout.fillWidth: true; title: qsTr("Downloaded") }
    }
}
```

With `modal: false` the sheet is an item at the edge of its parent, over what else is in
the parent. A body that shrinks beside it lies in the same parent and binds its margin at
the sheet's side to `coplanarMargin`, which grows and shrinks with the sheet frame by frame:

```qml
Item {
    anchors.fill: parent

    ListView {
        anchors.fill: parent
        anchors.rightMargin: details.coplanarMargin   // the sheet's side; mirrored layouts
                                                      // mirror the anchors as well
    }

    SideSheet {
        id: details

        coplanar: true
        headline: qsTr("Details")
    }
}
```

The component has no window size classes: the app decides from which window width it
shows a standard sheet beside the body, when it shows a modal one instead, and whether it
shows a sheet at all. `modal` may change while the sheet is shown (`modal: window.width <
840`, say): the sheet stays where it is in the other kind, without a slide, and emits no
`opened()` or `closed()` for it. A standard sheet takes every press, the wheel and the hover
on its surface, so that nothing under it reacts; a modal one is `Settling` while it slides in
and out.

#### Button group

Buttons in a row that react to each other: `MaterialButtonGroup`, the button group of
Material 3 Expressive, from Compose Material 3 (`ButtonGroup.kt`). The original has none. It
is the same in both levels of the style, since an app chooses it by name, and it moves by the
spring of `Theme.motionScheme` in both: it has no form without one. Its name is not
`ButtonGroup`, which is Qt Quick Controls' group of buttons of which one is checked
([decision 0025](decisions/0025-parts-the-source-lacks.md), "Names"). With `Theme.Material3`
the scheme is the standard one unless an app has set `Theme.motionScheme`, as the plain theme
of Compose Material 3 has the standard scheme.

```qml
MaterialButtonGroup {
    FilledButton { text: qsTr("Reply") }
    FilledButton { text: qsTr("Forward"); tonal: true }
    IconButton { icon.name: "archive"; variant: IconButton.FilledTonal; tooltip: qsTr("Archive") }
}

MaterialButtonGroup {
    connected: true
    Theme.styleVariant: Theme.Material3Expressive

    FilledButton { text: qsTr("Day"); checkable: true; autoExclusive: true; checked: true }
    FilledButton { text: qsTr("Week"); checkable: true; autoExclusive: true }
    FilledButton { text: qsTr("Month"); checkable: true; autoExclusive: true }
}
```

- **Children:** any buttons of the style, or any items. Each is as wide as its implicit width
  and keeps its height; the group sets its width and its place. The group is as high as its
  highest child, and its children stand at its top, or as `verticalAlignment` says
  (`Qt.AlignTop`, `Qt.AlignVCenter`, `Qt.AlignBottom`). In a mirrored layout they begin on the
  right. A child that an app hides has no place.
- **Standard:** the children are 12 apart (`spacing`). A child that is pressed grows by
  `expandedRatio` of its width, 0.15, and its neighbors give way, no more than their
  `ButtonGroupItem.compressionLimit` each, 24: the first and the last child take all of it
  from their one neighbor, a child between two takes half of it from each
  (`ButtonGroup.kt:718-769`). The growth comes and goes by the fast spatial spring of
  `Theme.motionScheme` (`ButtonGroup.kt:138`), a little beyond with the expressive scheme, in
  both directions: let go, the child is narrower than at rest for a moment. A child that is
  let go early still grows to three quarters of its way before it goes back
  (`ButtonGroup.kt:1035-1037`). Whether a child is pressed is its `down`, or its `pressed`
  where it has no `down`.
- **Connected** (`connected: true`): the children are 2 apart and have the shapes of a
  connected group (`ButtonGroup.kt:196-275`,
  `tokens/ConnectedButtonGroupSmallTokens.kt:25-36`): full corners at the two ends of the
  group, corners of 8 between the buttons, of 4 while a button is pressed, and a checked
  button is full all round. The first child that is shown is the leading one, the last the
  trailing one, a single child the leading one. A shape goes to the next as the shape of
  Compose's toggle button does (`ToggleButton.kt:1699-1720`, `internal/AnimatedShape.kt`):
  one number goes from 0 to 1 by the fast spatial spring and the corners are between the two
  shapes at that number, beyond the next shape for a moment with the expressive scheme; let
  go on its way a button turns round from rest, as the running original does (its code
  means to keep the velocity, but the way it turns round from was cancelled, which leaves
  none: `src/material3/buttons/cornershapemotion.h`), and to a third shape it begins anew
  from what is shown, at rest too. The group shapes the container of a button, its `background`
  where that has the corners of a `Rectangle`, as every button of the style has; the state
  layer and the outline follow. The buttons are checkable ones as a rule, which have the
  colors of a toggle button with `Theme.Material3Expressive` only; that one of them is checked
  is Qt's `autoExclusive` or `ButtonGroup.group`. The children do not grow when they are
  pressed unless one says so.
- **ButtonGroupItem** (attached to a child): `weight`, the share of what the children without
  one leave of a group that has a width (`ButtonGroup.kt:826-828`), 0 for none; the children
  with a weight fill the group exactly, the last of them taking what the shares of the
  others leave, so none of them is ever left out (`ButtonGroup.kt:629-652`);
  `animateWidth`, whether the child grows while it is pressed (`ButtonGroup.kt:837-851`), true
  in a standard group and false in a connected one unless it is set; `compressionLimit`, 24
  of a child that grows and 0 of one that does not, which so gives a neighbor that grows
  nothing (`ButtonGroup.kt:920, 1046-1056`), unless it is set;
  `alignment`, in the place of the group's `verticalAlignment` (`ButtonGroup.kt:859`).
- **What does not fit:** a group that is given a width shows the children that fit, from the
  first one. The rest is in the menu of an indicator at its end, a filled `IconButton` with
  the icon `more_vert` and the tooltip "More options", in English for the app to translate
  (`ButtonGroup.kt:294-333`; [decision 0018](decisions/0018-english-default-strings.md)): an
  entry for each button that clicks the button, named by the button's text, else by its
  `Accessible.name`, else by its `tooltip`, as an `IconButton` is named; a button without any
  of them gets a warning, once. The menu closes when other children are left out while it is
  open, or none. `overflowItem` is the
  indicator and `menu` its menu, both null until they are first needed; `visibleCount` says
  how many children are shown. The room of the indicator is taken first, and the spacing
  before it is not counted, as in the origin (`ButtonGroup.kt:698-709`); the indicator is
  then no wider than what the children that are shown and their spacing leave
  (`ButtonGroup.kt:711-713`), so it ends where the group ends: an indicator that is narrower
  than its tap target of 48 has its container at its place.
- **Assistive technology:** the group is no element of its own, as the origin's is a layout
  without semantics; its buttons are what they are outside it, a button that does not fit is
  not there, and the indicator is a button named "More options".
- **Otherwise than in Compose:** the numbers are logical pixels and not rounded, where the
  origin rounds each growth and each share of a weight to whole device pixels
  (`ButtonGroup.kt:634, 650, 732`). The way back of a child that is let go begins in the
  moment it is beyond three quarters of its way, where the origin looks once a frame, and
  never in the frame of the release. `animateWidth` has a default for every child, where the
  origin's scope lets only the buttons it makes itself grow (`clickableItem`,
  `toggleableItem`) and an app's own item when it asks for it. The buttons are the style's,
  with the original's sizes and paddings of the theme around them, where the origin's scope
  makes buttons with the padding of 24 of its baseline button (`ButtonGroup.kt:1087-1092`).
  A group without a width of its own never leaves a child out. A group whose children are all
  in the menu is as high as its indicator. Where the row with the full width of the
  indicator is wider than the group, the origin moves the whole row by half of that. A child
  that an app hides while it is in the menu is shown again when there is room. A checkable button in a connected group is the
  style's toggle button, at least 64 wide, where Compose's has no least width; the buttons of
  a group of which one is checked stay buttons that are selected, where Compose's samples
  give them the role of a radio button, which an app does by `Accessible.role`. An entry of the menu has the icon
  of its button with `Theme.Material3Expressive` only, as the style's `MenuItem` has. The menu opens under the indicator, its left edges on each other,
  and is kept in the window by the style's `Menu`, not by Compose's rules for a dropdown.
- **Not ported:** `horizontalArrangement` but for its spacing; a menu entry of an app's own
  for a child (`customItem`'s `menuContent`), so a child that is no button has no entry; an
  overflow indicator of an app's own; Compose's samples of a group in a column.
- It is compared with the running original
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)): the scenes
  `press_first`, `press_middle`, `tap_short`, `release_from_rest`,
  `press_again_on_the_way_back`, `connected_press_leading`, `connected_tap_select`,
  `connected_release_mid_press` and `overflow` of
  `tools/compose_reference`. The deliberate differences it shows: the growth of a
  pressed child and the way of a shape begin with the press or the release itself, where
  Compose's begin with the first frame after it (`ButtonGroup.kt:1034`), and Compose rounds
  the growth of each side to whole device pixels (`ButtonGroup.kt:732`), which the port does
  not.

#### Split button

A button with a second, smaller button at its end: `SplitButton`, the split button of
Material 3 Expressive, from Compose Material 3 (`SplitButton.kt`: its `SplitButtonLayout` with
a leading and a trailing button of `SplitButtonDefaults`). The original has none. It is the
same in both levels of the style and moves by the spring of `Theme.motionScheme` in both.

```qml
SplitButton {
    text: qsTr("Send")
    iconName: "send"
    trailingIconName: "keyboard_arrow_down"
    trailingText: qsTr("More ways to send")
    checkable: true
    onClicked: send()
    onCheckedChanged: ways.visible = checked
}
```

- **The two buttons:** `text` and `iconName` are the label and the icon of the leading
  button and `clicked()` its click; `trailingIconName` is the icon of the trailing button,
  `trailingText` its name for assistive technology, which is not drawn, and
  `trailingClicked()` its click. `checkable` makes the trailing button the origin's one with
  `checked` (`SplitButton.kt:872`): a click checks it. The origin gives the trailing button no
  icon and turns nothing round when it is checked; its samples do, and an app does it by
  giving another icon while `checked`.
- **Kinds** (`variant`): `SplitButton.Filled`, `Tonal`, `Elevated`, `Outlined`, with the colors,
  the outline and the shadows of Compose's buttons (`Button.kt:1222-1373, 1435-1497,
  1528-1539`): filled `primary` and `onPrimary`, tonal `secondaryContainer` and
  `onSecondaryContainer`, elevated `surfaceContainerLow` and `primary` with the shadow of the
  elevation 1, outlined no fill, `onSurfaceVariant` and an outline of 1 in `outlineVariant`.
  Under a mouse a filled and a tonal one have the shadow of the elevation 1, an elevated one
  that of 3; of the hover, the focus and the press the one that came last decides, and the
  focused and the pressed button have the shadow of rest (`Button.kt:1709-1746`). Disabled, the fill is `onSurface` at 10 %, tonal at 12 %, and the content
  `onSurfaceVariant` at 38 %, tonal `onSurface` at 38 %.
- **Sizes** (`sizeVariant`, a value of `ButtonSizeVariant`), from `XSmall` to `XLarge`
  (`SplitButton.kt:294-415, 509-650`; `tokens/SplitButtonXSmallTokens.kt` to
  `tokens/SplitButtonXLargeTokens.kt`): the height 32, 40, 56, 96 and 136; the leading
  button's paddings 12 and 10, 16 and 12, 24, 48 and 64, its icon 20, 20, 24, 32 and 40, the
  gap beside it 4, 8, 8, 12 and 16, its text `labelLarge`, `labelLarge`, `titleMedium`,
  `headlineSmall` and `headlineLarge`; the trailing button's paddings 13, 13, 15, 29 and 43
  and its icon 22, 22, 26, 38 and 50. Each button is at least 48 wide. The two are 2 apart
  (`spacing`).
- **Layout:** the two are as high as the higher one and stand side by side from the start,
  the trailing one at its own width, the leading one at its own or, in a `SplitButton` that
  is narrower, at what is left, and the trailing one no wider than the whole
  (`SplitButton.kt:146-199`). The whole is at least 48 high and
  the buttons lie in its middle; each takes the taps on itself.
- **Shapes:** full corners outside. The corners between the two are 4, 4, 4, 8 and 12 by the
  size, and 8, 12, 12, 20 and 20 on the button that is pressed; the checked trailing button
  is a circle, with a layer of its content color at 10 % over it (`SplitButton.kt:421-502,
  902-911`). A shape goes to the next as in a connected button group, by the default effects
  spring (`SplitButton.kt:697, 777, 889`), which is the same in both schemes and does not go
  beyond its end.
  The icon of the trailing button is moved towards its sharper corners by 0.11 of the
  difference between the corners of its two sides (`HorizontalCenterOptically.kt:62, 93`), so
  it is in the middle of the circle when the button is checked.
- **Parts:** `leadingItem` and `trailingItem`, the two buttons, each with its container as
  `background`; `labelItem`, `leadingIconItem`, `trailingIconItem`; `checkedLayerItem`, null
  until the trailing button is first checked.
- **Assistive technology:** two buttons, the leading one named by its label, the trailing one
  by `trailingText`; a checkable trailing button is a button that is selected or not, and
  checked for the platforms that are told so, as an `IconButton` of the style. The whole is
  no element.
- **Otherwise than in Compose:** the content of the two buttons is a label and icons, where
  the origin's is the app's; the size is one value, where the origin's app gives the height,
  the paddings, the shapes, the icon sizes and the text style one by one; the shadow goes to
  that of another state over the 200 ms of the style's container, and the label and the
  icons take the color of another state over 200 ms, where the origin has durations of its
  own for the elevation and the color at once; nothing is rounded to whole device pixels,
  the optical offset neither; the keyboard gives the focus and a tap does not, as with every
  button of the style; the two buttons are enabled or disabled together, by the
  `SplitButton`'s `enabled`, where each of the origin's has its own; the shadow of the
  elevated kind is the style's `ElevationShadow` for the origin's elevations of 1 and 3, the
  original's shadow of that elevation and not what Android draws for it; a trailing button
  without `trailingText` has no name.
- **Not ported:** shapes, colors, elevation, border and paddings as arguments of each button;
  a trailing button with a label.
- It is compared with the running original
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)): the scenes
  `press_leading_small`, `press_leading_large`, `press_trailing`, `tap_check`, `uncheck` and
  `release_mid_press` of `tools/compose_reference`. The deliberate differences it shows: the
  way of a shape begins with the press or the release itself, where Compose's begins with
  the first frame after it, and Compose puts the trailing icon on whole device pixels, which
  the port does not.

#### Wavy progress indicators

Progress indicators whose line is a wave: `LinearWavyProgressIndicator` and
`CircularWavyProgressIndicator`, the wavy progress indicators of Material 3 Expressive, from
Compose Material 3 (`WavyProgressIndicator.kt`, with what they draw in
`internal/LinearWavyProgressModifiers.kt` and `internal/CircularWavyProgressModifiers.kt`).
The original has none: its `LinearProgressIndicator` and `CircularProgressIndicator`, which
the style has too, have no wave. Their four functions are stable API of Compose Material 3
1.5.0. They are the same in both levels of the style, and they move by durations and curves
and by no spring, whatever `Theme.motionScheme` is: the origin gives them animation specs of
their own.

```qml
LinearWavyProgressIndicator {
    value: upload.progress
}

CircularWavyProgressIndicator {
    indeterminate: true
}
```

- **Value:** `value`, `from`, `to` and `indeterminate` are those of Qt's `ProgressBar`; the
  origin's progress is the share of the way, within 0 and 1.
- **Linear, with a value:** a line from the start to the value, with round ends, a gap, and
  the track to the end, in which a dot marks the end, the stop indicator. The line is a wave
  of the length 40 (`wavelength`) that reaches 3 above and below the middle of a height of
  10: half of the height less the stroke. The gap (`gapSize`) is 4 and grows with a line
  that just begins; the stop indicator (`stopSize`) is 4 wide, never thicker than the track,
  and shrinks to nothing from 97.5 percent of the way on, where the line reaches it
  (`internal/LinearWavyProgressModifiers.kt:729-777, 841-1139`).
- **Linear, indeterminate:** two wavy lines of the wavelength 20 run over the track one
  after the other in a cycle of 1750 ms: the head and the tail of the first in 1000 ms, begun
  at 0 and 250 ms, those of the second in 850 ms, begun at 650 and 900 ms, each by the
  emphasized accelerate curve (`ProgressIndicator.kt:980-1063`). There is no stop indicator.
- **Circular, with a value:** an arc from twelve o'clock clockwise, with round ends, and the
  rest of the circle as the track, after a gap of 4 at each end of the arc. The wave is a
  star with rounded corners that has as many tips as wavelengths of 15 fit round the circle,
  at least five: nine in an indicator of 48 with a stroke of 4
  (`internal/CircularWavyProgressModifiers.kt:1341-1355`). It is drawn in the box that the
  stroke leaves, so that the stroke lies in the indicator.
- **Circular, indeterminate:** the arc is a tenth of the circle long, grows to 87 percent in
  3000 ms, evenly, and shrinks again in another 3000 ms by the standard curve; in those
  6000 ms the picture turns three times at an even speed and a quarter turn more every
  1500 ms, each in 300 ms and evenly (`ProgressIndicator.kt:930-977, 1068-1076`). The origin
  names the emphasized decelerate curve for the quarter turns, but on the keyframes they end
  at, and the curve of a keyframe is that of the time after it: it lies on the times the
  indicator rests.
- **The amplitude** (`amplitude`), from 0, a flat line or a part of a circle, to 1, the whole
  wave. With a value it is 1 between a tenth and 95 percent of the way and 0 at and outside
  them, unless an app binds it otherwise, to `position` for a function of the progress as the
  origin takes one (`WavyProgressIndicator.kt:490-497`); indeterminate it is 1. A change
  takes 500 ms, by the standard curve when the wave grows and by the emphasized accelerate
  curve when it shrinks (`WavyProgressIndicator.kt:501-512`); an indicator is made with its
  amplitude, and the indeterminate circular one draws the amplitude it is given at once.
  While the amplitude of a circular indicator is on its way, its line is the morph between
  the circle and the star.
- **The wave moves** by `waveSpeed` in a second, one wavelength unless an app says
  otherwise, towards the start of a linear indicator and round a circular one; 0 is a wave
  that stands. It moves only while it is drawn.
- **Sizes and colors:** the linear indicator is 240 by 10 and clips what it draws, the
  circular one 48 by 48; `strokeWidth` and `trackStrokeWidth` are 4. `color` is `primary`,
  also of the stop indicator, and `trackColor` `secondaryContainer`
  (`WavyProgressIndicator.kt:400-487`, `tokens/ProgressIndicatorTokens.kt`). In a
  right-to-left layout the picture of the linear one is turned by half a turn.
- **Parts:** `indicatorItem`, the box in which the track and the line are drawn, turned as
  the picture of an indeterminate circular indicator is; the linear one's
  `stopIndicatorItem`, null while there is none.
- **Assistive technology:** a progress bar with its value and its range; indeterminate, an
  indicator without a value. No stop of the keyboard.
- **Nothing runs** unless something moves and somebody sees it: an indicator with a value
  and a flat line has no animation, one with a wave has the animation of its wave, and an
  indicator that is not visible has none. A change that nobody sees is there at once.
- **Cost:** making a linear one takes what a `LinearProgressIndicator` takes; a circular one
  about what a `LoadingIndicator` takes, three times a `CircularProgressIndicator`. The star
  and the circle of a number of waves are made once for all indicators with that number. A
  frame of a wave that moves makes its path anew, which Qt Quick Shapes then strokes: some
  10 microseconds for a linear indicator of 240 and some 20 for a circular one of 48 in an
  optimized build, both together. These figures are a lower bound: they time the step of
  the clock, the parsing of the path's text and the making of the stroke's triangles, and
  not the notification of the QML bindings, the path object or the sync of the scene graph.
- **Otherwise than in Compose:** a length along a curve is the curve's own, where Android
  measures the short lines it flattens the curve into, so the end of a line can lie
  elsewhere, by an estimate of the order of half a device pixel, the tolerance of that
  flattening (not measured); a change of the amplitude that comes while the amplitude is on
  its way begins when that way has ended, where the origin takes it up when its draw cache
  is next made anew, with a change of the value, with another function for the progress or
  the amplitude, with another size, and once after an amplitude animation has begun, or
  never (`internal/LinearWavyProgressModifiers.kt:339-355, 413-417`); the wave of the
  linear indicator does not move while the line is flat, so when the wave comes back it is
  where it stood, where the origin's has gone on unseen; the wave of a circular indicator
  with a value moves from the first step after its amplitude rises, where the origin's
  begins a frame or two later (`internal/CircularWavyProgressModifiers.kt:346, 559,
  626-631`); the number of waves of a circular indicator is that of its size at every
  moment, also for the speed of the wave and for the morph, and another `wavelength` is
  drawn at once, where the origin's setter starts the wave's animation again and draws the
  new number only with the next thing that makes its draw cache anew
  (`internal/CircularWavyProgressModifiers.kt:262-269`); a wavelength so short that a
  linear indicator would need more than 10000 half waves is drawn as a flat line; an
  indicator that becomes indeterminate or gets a value begins again, as the origin's two
  kinds are two components; Qt's renderer for curves draws a cubic curve as quadratic ones
  that approximate it; nothing is rounded to whole device pixels.
- **Not ported:** the cap, the join and the path effect of the origin's `stroke` and
  `trackStroke`, which are two widths here, with round caps, the origin's default; the room
  of 10 above and below the linear indicator that the origin adds for a screen reader.
- It is compared with the running original by `tools/compose_reference`
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)); what its
  scenes show and leave open is in that tool's README. The scenes were to cover, for each
  of the two indicators: a value at rest in the
  wave's range with the wave moving for a second; the amplitude rising, a jump of the value
  across 0.1, and falling, across 0.95; a jump of the value from 0 to 1 at once, where the
  amplitude rises and has to fall again, which is the change on the way that the origin
  loses and the port takes up, to be entered as an expectation; the start of an
  indeterminate indicator and two of its cycles; and for the linear one the value going
  from 0.5 to 1 and back to 0.5 after a pause, for the phase at which the wave comes back
  after it was flat, the other expectation, and the stop indicator from 0.95 to 1.

#### Floating action button menu

A floating action button that opens into a list of actions above it: `FloatingActionButtonMenu`
with its items, `FloatingActionButtonMenuItem`, and the button that opens it,
`ToggleFloatingActionButton`, the FAB menu of Material 3 Expressive, from Compose Material 3
(`FloatingActionButtonMenu.kt`). The original has none: its `material_ui` has no menu of a
floating action button and no speed dial. The three are the same in both levels of the style
and move by the springs of `Theme.motionScheme` in both.

```qml
FloatingActionButtonMenu {
    anchors.right: parent.right
    anchors.bottom: parent.bottom
    expanded: fab.checked
    Keys.onEscapePressed: fab.checked = false

    button: ToggleFloatingActionButton {
        id: fab

        icon.name: "add"
        checkedIconName: "close"
        text: qsTr("Toggle menu")
    }

    FloatingActionButtonMenuItem {
        text: qsTr("Reply")
        icon.name: "reply"
        onClicked: fab.checked = false
    }
    FloatingActionButtonMenuItem {
        text: qsTr("Forward")
        icon.name: "forward"
        onClicked: fab.checked = false
    }
}
```

- **The button** (`ToggleFloatingActionButton`, on `T.Button`): a click checks and unchecks
  it. It is a type of its own and no form of `FloatingActionButton`, which is the
  original's: the origin builds it of a box of its own
  (`FloatingActionButtonMenu.kt:444-575`). `sizeVariant` is
  `ToggleFloatingActionButton.Baseline`, 56 wide and high with corners of 16 and an icon of
  24, `.Medium`, 80 with corners of 20 and an icon of 28, or `.Large`, 96 with corners of 28
  and an icon of 36 (`:591-626, 713-729`); checked, each is a circle of 56 with an icon of 20
  (`:730-734`). The fill goes from `primaryContainer` to `primary` and the icon from
  `onPrimaryContainer` to `onPrimary` (`:580-584, 611-615`; `backgroundColor`,
  `checkedBackgroundColor`, `foregroundColor`, `checkedForegroundColor`). `icon.name` is its
  icon and `checkedIconName` the one it shows beyond half of its way, as the origin says its
  content typically does (`:439-440`); `text` is its name for assistive technology and is
  not drawn. The control keeps the size of the unchecked button and the container stands in
  it at the top and the end, or where `contentAlignment` says (`:450, 517-518`); only the
  container takes a press (`:548-553`). The shadow is that of the elevation 6 in every
  state (`:537, 735-736`).
- **Its motion:** `checkedProgress`, read-only, goes from 0 to 1 by the fast spatial spring
  (`:456-461`), and the size, the corners, the colors and the icon follow it. It is kept in
  no range, as in the origin (`:584-624`): with the expressive scheme the button is smaller
  than 56 for a moment on its way there and larger than its unchecked size on its way back.
  A click on the way bends the motion: the spring goes on with the velocity it has, as the
  origin's `animateFloatAsState` does.
- **An item** (`FloatingActionButtonMenuItem`, on `T.Button`): `text` and `icon.name`, the
  label in `titleMedium` and an icon of 24 before it, 8 apart; 56 high, at least 56 wide,
  with 24 before and after its content and a full shape, `primaryContainer` with
  `onPrimaryContainer` (`backgroundColor`, `foregroundColor`), without a shadow
  (`:330-414, 743-754`; `tokens/FabMenuBaselineTokens.kt`).
- **The menu** (`FloatingActionButtonMenu`, on `Item`): `button` is the button and the
  children are the items, from the top. The items are 4 apart and end 8 above the button,
  which stands 16 above the bottom of the menu; the whole has 16 at its sides
  (`:127, 160, 185-188, 266-305, 737-748`). All stand at the side of
  `horizontalAlignment`: `Qt.AlignRight`, the end, by default, `Qt.AlignLeft`, the start, or
  `Qt.AlignHCenter` (`:120`), turned round in a mirrored layout. The menu is as wide as its
  widest item at the moment or its button, and as high as its button with the 16 below it
  while no item is placed, as all of it otherwise (`:168-177, 292`); in an item that is
  larger it stands at the bottom and at the side of the alignment. `count`, `itemAt(i)` and
  `shownCount` say how many items there are, give one and say how many are shown.
- **Expanding** (`expanded`): the items come one after the other, the one nearest to the
  button first, and go the other way round. A count goes to the number of items by the
  slow effects spring and back to 0 (`:205-218, 253-261`), and the item `i` of `count` is
  shown while `i >= count - shownCount` (`:283`). The count is a whole number, the spring's
  place cut towards zero, and its way is over, on its end, where the spring is last 1 from
  it: the origin gives the spring that threshold so that the last item does not wait for
  the spring's tail (`:210-217`), and with it the last two items come together. An item
  that is shown goes to its own width by the fast spatial spring and to the opacity 1 by the
  fast effects spring, and back to no width and no opacity (`:342-343, 355-370`); its
  content keeps its size, stands at the side of the alignment and is cut (`:384-393`). With
  the expressive scheme an item is wider than its own width for a moment. An item is not
  placed while its opacity is 0 (`:372-375`). It fades as one picture, as the origin places
  it with a layer of its opacity (`:374`): the container and the content of a
  `FloatingActionButtonMenuItem` are drawn into a layer while its opacity is between 0 and
  1, and never at rest, so its container does not show through its icon and its label. The
  layer is that of an item inside it (`pictureItem`), not the item's own: Qt draws the
  layer of an item as wide as the item's width rounded up to whole pixels, from a whole
  pixel, so an item whose width moves would be drawn up to 2 pixels too wide while it
  fades. The item inside is as wide as the item's own width in whole pixels and does not
  change while the item is narrower; the item cuts it at the width the menu gives it.
- **Collapsed on the way, and expanded again:** nothing steps. The count goes on from the
  whole number it shows, with its velocity cut to a whole number, since the origin's
  animation is one of `Int` (compose animation core: `Animatable.kt:230, 233-240`,
  `VectorConverters.kt:84-85`); the width and the opacity of each item go to their other
  end with the velocity they have. That the velocities are kept rests on reasoning about
  the order in which the origin cancels: it starts each of these animations from a
  coroutine that nothing cancels (`:257-259, 361, 368`), and `animateTo()` reads the
  velocity before it stops the animation before it (`Animatable.kt:230, 299, 324-326`).
  The comparison with the running original is to confirm it.
- **Closing is the app's:** the origin has no scrim and never collapses its menu by itself.
  An app sets `expanded`, or the button's `checked`, to false where it wants that: in the
  `clicked()` of an item, at Escape or the back key (`Keys.onEscapePressed` on the menu,
  which the keys of its button and its items reach), at a press on what lies behind the
  menu.
- **An item of the scene, no popup:** the origin's is a layout of the page that stands
  where its app puts it, as a rule in the place of the floating action button
  (`:126-191`). A `Popup` of Qt Quick Controls would lie over the scene in the window's
  overlay, take the focus and close by itself at a press outside it and at Escape (its
  `closePolicy`), none of which the origin does.
- **Keyboard:** from the button, while the menu is expanded, Tab without Shift and Down lead
  to the first item at the top (`:138-152`); Tab goes on through the items and from the last
  one to the button, Shift+Tab the other way: Compose's focus goes in the order in which a
  layout places (compose ui: `focus/OneDimensionalFocusSearch.kt:221-224`), and the menu
  places its items before its button (`:182, 188`). Space, Return and Enter click the button
  and an item. `button` has to be the control that has the focus itself: the keys are
  filtered on it, and an item around a control never sees its Tab key. An item that goes
  while it has the focus gives the focus to the button, with the reason of the Tab key.
- **`visible` of an item is the app's:** an item that an app hides is no item of the menu,
  also one it hides while the menu is collapsed, and one again when it is shown. So the menu
  does not hide an item by its `visible`: while an item's opacity is 0 it is the child of an
  item of the menu that is not visible, so its `parent` is not the menu then, and `visible`
  reads false. A child without a width of its own or without a height has no place, so a
  `Repeater` may make the items.
- **Parts:** the menu's `button` and `itemAt(i)`; an item's `background`, `labelItem` and
  `iconItem`; the button's `background` and `iconItem`.
- **Assistive technology:** the button is a button that is checked or not, told as
  `TellsChecked` tells it, named by its `text`; the origin's is a toggleable without a role
  (`:548-553`). An item is a button named by its label, and is there only while it is shown
  (`:665-711`). The menu is no element. Qt has no state for "expanded" that QML can set, so
  that the button is checked says it.
- **Otherwise than in Compose:** no number is rounded to whole device pixels, where the
  origin measures and places in whole pixels (`:160, 266, 387, 556, 643`); the count of the
  stagger is the one whole number that is kept, since it is the origin's arithmetic and no
  rounding of a picture. A way begins at the change, where the origin's begins with the
  frame after it. The width and the opacity of an item and the progress of the button rest
  when their spring is nearer than a thousandth to its end and slower than that, as every
  spring of the style, where the origin's rest at their estimated duration for the
  threshold 0.01. The colors of the button are mixed channel by channel, as the original
  mixes colors, where Compose goes through the Oklab color space. The state layer of the
  button is `onSurface`, the content color of a page: the origin's ripple takes the content
  color around the button, which the button does not set. The ripple is the style's and has
  the container's shape, where the origin's is a circle around the unchecked container
  (`:520-526`). The content of a narrower item is cut at the item's box, where the origin
  cuts at its round shape (`Surface.kt:564`), a difference of less than 2 pixels at a round
  end for a content of 24 high. The keyboard gives the focus and a tap does not, as with
  every button of the style. The focus goes to the button when the item that has it goes,
  where Compose, by reading, leaves it on the node that is no longer placed; Qt would leave
  it on an item that is not seen, which Space and Return would click. The arrow keys do not
  move the focus among the items, which
  Compose's focus system does for every layout. Every child of the menu but its button is
  an item that comes and goes; the origin's menu would never hide a child that is no
  `FloatingActionButtonMenuItem`. Such a child fades as Qt Quick fades, each of its children
  by itself: the menu sets no layer on an item of an app, and an app that wants one picture
  gives the child `layer.enabled: opacity > 0 && opacity < 1`, on an item in the child that
  does not change its size, since Qt draws a layer in whole pixels. The picture of a
  `FloatingActionButtonMenuItem` is drawn where it stands, which is on no whole device pixel
  while the item comes, so for the 50 ms of a fade its content may lie up to half a device
  pixel beside where it is drawn at rest. An item that is given another parent while
  the menu moves it is opaque and at its own width again.
- **Not ported:** the scrolling of items that are higher than the room the menu is given
  (`:203, 227-239, 294`): they stand from the bottom upwards and beyond the menu's top,
  not cut, and can be clicked there; a content of an app's own in an item and in the
  button; the button's size, corners and colors as functions of its progress. The origin's
  function that is given its progress is private in this version (`:504-516`).
- It is compared with the running original by `tools/compose_reference`
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)), in both
  motion schemes: the scenes with one trigger, the button checked and unchecked in its
  sizes and the menu expanding and collapsing. The scenes with a second trigger still wait
  to be recorded: `toggle_uncheck_mid_check`, `menu_collapse_mid_expand`,
  `menu_expand_mid_collapse` and `menu_item_added`. Each scene with the reading it tests:
  - `toggle_check` and `toggle_uncheck` in the three sizes, the container and the icon as
    tracks: the fast spatial spring, the sizes, corners and icons at the ends, and that the
    progress is kept in no range (smaller than 56, larger than the unchecked size).
  - `toggle_uncheck_large_overshoot`, the way back of the medium and the large button with
    the expressive scheme: that a container larger than the control lies in its middle and
    not at its corner, about 2 pixels for a few frames (compose ui: `layout/Placeable.kt:76-89`).
  - `toggle_uncheck_mid_check`: that the progress keeps its velocity at a new end.
  - `menu_expand` and `menu_collapse` with three and with six items, each item's box as a
    track: the order, the moments at which the count reaches each item, that the last two
    come together, the width by the fast spatial and the opacity by the fast effects spring,
    and by how many frames an item begins after the count has reached it: the port begins in
    the same step, the origin by reading a frame or two later.
  - `menu_collapse_mid_expand` and `menu_expand_mid_collapse`: the three readings that rest
    on the order of Compose's cancellation: that the count goes on from the whole number it
    shows with its velocity cut to a whole number, and that the width and the opacity of an
    item keep their velocity.
  - `menu_item_added`, an item more while the menu is expanded: that it is there at once and
    the count's way of 1 is over at once.
  - `menu_expand_start` and `menu_expand_rtl`: the sides of the items and of their content
    on the way.

  The deliberate differences to enter as expectations: a way begins at the change and not a
  frame later, and nothing is on whole device pixels.

#### Floating toolbars

A toolbar that floats over the content of a page: `HorizontalFloatingToolbar`, its items in a
row, and `VerticalFloatingToolbar`, its items in a column, the floating toolbars of Material 3
Expressive, from Compose Material 3 (`FloatingToolbar.kt`), each alone or beside a floating
action button, `FloatingToolbarFloatingActionButton`. The original has none: its
`material_ui` has toolbars only for a text selection and for spelling suggestions. Both are
the same in both levels of the style and move by the springs of `Theme.motionScheme` in both.

```qml
HorizontalFloatingToolbar {
    id: toolbar

    anchors.horizontalCenter: parent.horizontalCenter
    anchors.bottom: parent.bottom
    anchors.bottomMargin: 16
    expanded: true

    leadingContent: [
        IconButton {
            icon.name: "arrow_back"
            text: qsTr("Back")
            color: toolbar.toolbarContentColor
        }
    ]
    trailingContent: [
        IconButton {
            icon.name: "more_vert"
            text: qsTr("More")
            color: toolbar.toolbarContentColor
        }
    ]

    IconButton {
        icon.name: "edit"
        text: qsTr("Edit")
        color: toolbar.toolbarContentColor
    }
    IconButton {
        variant: IconButton.Filled
        icon.name: "add"
        text: qsTr("Add")
    }
}
```

- **The contents:** the children are the content, which is always shown. `leadingContent`
  and `trailingContent` stand before and after it, above and below it in the vertical
  toolbar, while `expanded` is true (`:1515-1522, 1549-1557, 1739-1746, 1773-1781`).
  `expanded` is true unless an app says otherwise; the origin has no default for it. Each
  content is a row or a column of its items at their own sizes, without a gap; an item that
  is lower than its row stands at its top, one that is narrower than its column at its start
  (`:1520, 1547, 1555, 1744, 1771, 1779`).
- **Sizes:** 8 around the contents (`:677-683`), and at least 64 across (`:634, 1507, 1731`),
  in which each content lies in the middle. Icon buttons of 48, which the style's are where
  the theme pads the tap targets, make it 64. The toolbar is as long as its contents: it is
  anchored, not stretched; one that is given more room has its contents in the middle
  (`:1510, 1734`). The origin keeps a toolbar 16 from the edges of the screen
  (`ScreenOffset`, `:689`), which is the app's margin here.
- **Colors:** `colors` is `HorizontalFloatingToolbar.Standard` (the default) or `.Vibrant`
  (`:761-771, 1108-1142`): `toolbarContainerColor` is `surfaceContainer` or
  `primaryContainer` and `toolbarContentColor` `onSurface` or `onPrimaryContainer`; each is a
  property that an app may set. The colors of a floating action button beside the toolbar,
  which the origin keeps in the same object, are the button's own here: a
  `FloatingToolbarFloatingActionButton` takes those that go with the toolbar's `colors`. The toolbar gives its items no color: the origin hands
  `toolbarContentColor` down as the content color (`:1513`), for which Qt Quick has no
  counterpart, so an item that is to have it reads it, as the icon buttons above.
- **The container** is `background`, in the full shape (`:669-670, 1502-1508`), the whole
  toolbar, without a shadow (`:640, 646`).
- **Its motion:** the leading and the trailing content each stand in a box of their own
  (`leadingItem`, `trailingItem`) whose length along the toolbar moves, as the origin's
  `AnimatedVisibility` with `expandHorizontally()` and `shrinkHorizontally()` or the vertical
  ones does; the content keeps its size and is cut by the box.
  - A way in goes from no length and from rest to the length of the content, a way out to
    no length, both by the fast spatial spring of the motion scheme (`:695-699, 739-755`).
    After a way out the box is not visible.
  - A new end on the way: a transition of Compose that is given another target is at the
    one it gave up (compose animation core: `Transition.kt:1318-1337`). So collapsing is
    always the way out, by the fast spatial spring from the length of the moment with the
    velocity it has, also on a way in that had never ended, and the content stays until
    that way has ended (compose animation: `AnimatedVisibility.kt:811-817, 961-966`).
    Expanding while the content is still there is neither the way in nor the way out: it
    goes by a spring of the stiffness 400 without a bounce, velocity kept
    (`EnterExitTransition.kt:1299-1307, 1442-1443`).
  - Where the content stands in its box is the alignment of the way: on a way in the
    horizontal leading content at the left of its box and the trailing one at the right, the
    vertical leading one at the bottom and the trailing one at the top (`:1517, 1552, 1741,
    1776`); on a way out the horizontal leading content at the right and the trailing one at
    the left, the vertical ones as on their way in (`:1518, 1553, 1742, 1777`). The
    alignment is taken when a way begins from rest and kept until the content rests again
    (`EnterExitTransition.kt:1352-1356`): a way out that turns back keeps the alignment of
    the way out, and nothing steps.
  - A way in of a horizontal toolbar that is collapsed before it ended keeps the alignment
    of the way in, while the way out has the other one. For that the origin moves the
    content by an offset, from none to the length of the content, to the left for the
    leading and to the right for the trailing content, by a spring of the stiffness 400
    without a bounce, from rest; expanded again, the offset goes back to none with the
    velocity it has (`EnterExitTransition.kt:1257-1261, 1327-1346, 1377-1380, 1402-1408`).
    The vertical toolbar has the same alignment on both ways and no offset.
  - Left and right are those of the scene, also in a mirrored layout
    (`EnterExitTransition.kt:1403`).
  - The length of a box is never below none (`EnterExitTransition.kt:1376`) and beyond its
    content's where the spring goes beyond. A content whose length changes on its way in
    goes on to the new length; at rest a box has the length of its content at once.
  - The scheme is asked when a way begins. What a toolbar is made with is there at once,
    and so is a change that nobody sees. The toolbar's size does not step at a change: a box
    is shown with the length it has.

  What happens at a new end on the way follows the lines named and is not confirmed by the
  running original yet; what the origin does when a content's length changes on its way was
  not read.
- **With a floating action button** (`floatingActionButton`, as a rule a
  `FloatingToolbarFloatingActionButton`; `:278-311, 447-480, 1564-1695, 1788-1919`) a toolbar
  is another one, as the origin's function with that argument is. It has no leading and no
  trailing content; what an app gave for them is not shown.

  ```qml
  HorizontalFloatingToolbar {
      id: toolbar

      floatingActionButton: FloatingToolbarFloatingActionButton {
          icon.name: "add"
          text: qsTr("Add")
          onClicked: toolbar.expanded = !toolbar.expanded
      }

      IconButton {
          icon.name: "edit"
          text: qsTr("Edit")
          color: toolbar.toolbarContentColor
      }
  }
  ```

  - `expandedProgress`, read-only, goes from 0, collapsed, to 1, expanded, by the fast
    spatial spring of the motion scheme, and a new end on its way keeps the velocity: it is
    the float of a transition (`:1580-1581`). It is kept in no range.
  - The whole is always as long as the toolbar at its own length (its content with the
    padding of 8), the gap of 8 and the smallest button, 56, and 80 across (`:1153, 1160,
    1622, 1658-1662`). The toolbar is its own length times the progress, never shorter than
    nothing nor longer than its own length (`:1643-1656`), at least 64 across, in the
    middle. The button is a square of 56 at the progress 1 and of 80 at 0, and smaller and
    larger than these where the expressive spring goes beyond (`:1629-1639`). The button
    keeps its outer edge and grows towards the toolbar; the toolbar keeps the edge at the
    button's side, and its content stands at its start inside the padding and is cut by the
    room that is left (`:1589-1591`).
  - `floatingActionButtonPosition` is `HorizontalFloatingToolbar.End` (the default) or
    `.Start`, for the vertical toolbar `VerticalFloatingToolbar.Bottom` (the default) or
    `.Top` (`:1224-1270`); a mirrored layout turns start and end round.
  - `background` is the toolbar alone. `containerElevation`, read-only, is 1 while it is
    expanded and none while it is collapsed, by the progress, which is not taken beyond 1
    for it (`:655-666, 1681-1686`).
  - The button is a child of the toolbar, and the Tab key comes to it after the content
    (`:1586-1618`). The toolbar sets its size and its place while the button is its child:
    one that an app gives another parent, or that the toolbar no longer names, is left as it
    is, with the size it was given last. Any item may be the button. One that is destroyed
    is a button that is set to none.
  - Along the toolbar everything stands from the start of the item: a toolbar beside a
    button that is given more room than it needs does not put itself in the middle, as the
    origin's layout has the size it computes (`:1680`). It is anchored, not stretched.
  - While the progress rests at 0 the content is not visible, so that neither the Tab key
    nor assistive technology comes to what has no room, and the focus goes on to the next
    item, as a rule the button. The origin keeps the content composed in a room of no size.
    What an app does with the `visible` of an item of the content meanwhile, the toolbar
    sees with the change that expands it.
- **`FloatingToolbarFloatingActionButton`** (on `T.Button`) is the origin's
  `StandardFloatingActionButton` and `VibrantFloatingActionButton` of
  `FloatingToolbarDefaults` (`:839-911`), one type for the two, which differ in their
  colors: `colors` is `FloatingToolbarFloatingActionButton.Standard` (`primaryContainer`) or
  `.Vibrant` (`tertiaryContainer`), with the content color of each (`backgroundColor`,
  `foregroundColor`). Beside a toolbar it is the toolbar's `colors` unless an app sets it,
  so that `colors` on the toolbar alone gives the pair the origin has (`:1108-1142`); alone
  it is standard. It fills the size it is given (`:851, 898`), 56
  where no toolbar sizes it, with corners of 16 at every size
  (`FloatingActionButton.kt:1013-1014`) and the elevation 3, 6 under the mouse unless it is
  pressed (`:855-861, 902-908`). `icon.name` is its icon, 24 in its middle, `text` its name
  for assistive technology. It is a type of its own and no form of the style's
  `FloatingActionButton`, which is the original's, with the original's sizes and elevations.
  Parts: `background`, `iconItem`.
- **`FloatingToolbarVerticalNestedScroll`** asks a toolbar to collapse and to expand as the
  list below it scrolls: the origin's modifier `floatingToolbarVerticalNestedScroll`
  (`:931-947, 1013-1106`), here an object that is told the `Flickable`.

  ```qml
  ListView {
      id: list

      FloatingToolbarVerticalNestedScroll {
          flickable: list
          expanded: toolbar.expanded
          onExpand: toolbar.expanded = true
          onCollapse: toolbar.expanded = false
      }
  }
  ```

  `collapse()` comes when the content has gone up, towards its end, by
  `collapseScrollDistanceThreshold` since the toolbar expanded or the direction turned, and
  `expand()` when it has come down again by `expandScrollDistanceThreshold`, both 40 unless
  they are set (`:935-936, 1148`); `expanded` is the toolbar's state, from which the way is
  counted anew when it changes. As in the origin each signal comes again with every further
  step in its direction (`:1046-1062`), so a handler sets a state and does not toggle one.
  `reverseLayout` turns the directions round, for a list that grows upwards. What is counted
  is the change of `contentY` within the range the `Flickable` can scroll, by whatever it
  comes: what a `Flickable` shows beyond its ends is no scrolling, as the origin counts what
  the content consumed. So a position that an app sets counts too, where the origin's node
  hears the scrolling of gestures: a `Flickable` tells no difference that holds for every
  way of scrolling it (its `moving` is that of its own drag or flick, and a scroller of an
  app's own writes `contentY`). An app that restores a position sets it before it sets
  `flickable`, or sets the toolbar's `expanded` after it. What is no `Flickable` is followed
  by nothing, with a warning. A content that becomes shorter than the view is no scrolling:
  the toolbar stays as it is, as in the origin. The thresholds are logical pixels, not
  rounded; a change of the content's height that moves the range is not told from
  scrolling.
- **`visible` of an item is the app's:** an item that an app hides has no place, and one
  again when it is shown. The toolbar never writes the `visible` of an item: what it does
  not show is the child of a box of its own that is not visible, as a
  `FloatingActionButtonMenu` keeps an item it does not show, here without moving items, which
  are the children of their content's row at all times. A child without a width or without
  a height has no place, so a `Repeater` may make the items.
- **Keyboard:** the Tab key goes through the leading content, the content and the trailing
  content. It does not come to what the toolbar does not show, and the focus never stays
  there: when a box goes that has it, the focus goes to the next item the Tab key would
  reach, or to none; an item that has the focus of a focus scope which is not the active one
  loses it too. A handler of that focus may expand the toolbar again: the content is then
  shown.
- **Parts:** `background`; `leadingItem`, `contentItem` and `trailingItem`, the boxes of the
  three contents, null while a content has never had anything; `floatingActionButton`. `moving` says whether a box
  is on its way, and `forceLayout()` places everything at once.
- **Assistive technology:** the toolbar is no element, as the origin's row has no role; its
  items are, those that are shown.
- **Mirrored:** in a mirrored layout the leading content is at the right and each row goes
  from the right; in a vertical toolbar only the side of a narrower item changes.
- **Otherwise than in Compose:** no number is rounded to whole device pixels, where the
  origin animates and places whole pixels. A way begins at the change, where the origin's
  begins with the frame after it. A box, and the progress of a toolbar beside a button, rest
  when their spring is nearer than a thousandth to its end and slower than that, as every
  spring of the style, where the origin's rest at the duration it estimates: the origin's
  progress ends with a step of about a hundredth of its way (1.3 of 112 for a toolbar of
  three icon buttons with the expressive scheme), which the port does not make. The items do not take the toolbar's content color by
  themselves. A toolbar that is given less room than it needs does not shrink a content.
  Nothing is cut by the round shape of a toolbar without a button, where the origin's layer
  cuts the whole toolbar by it (`:1502-1506, 1726-1730`): a focus ring, a ripple or an item
  with corners that reaches into a round end shows there.
  Beside a button, the content is cut by the rectangle inside the padding and not also by
  the round shape of the toolbar (`:1687-1691`); the elevation of the toolbar is never below
  none, where the origin hands a negative number to its layer while the expressive spring is
  below 0; the shadows of the toolbar and of the button are the style's `ElevationShadow`,
  the original's shadow and not Android's, and the button's elevation changes at once, where
  the origin's floating action button moves it in durations of its own; the button's content
  is an icon and nothing an app composes; under the mouse the button has the elevation 6
  unless it is pressed, also with the focus of the keyboard, as the style's
  `FloatingActionButton` decides, where the origin takes the elevation of the interaction
  that came last (`FloatingActionButton.kt:1322-1347`).
  A toolbar stays collapsed while assistive technology is in use, where the origin expands
  it while touch exploration is on (`:188-197`): Qt says only whether anything has asked for
  accessibility (`QAccessible::isActive()`), which every tool that reads the screen does,
  and tells no change of it; so an app keeps a toolbar expanded where that matters.
- **Not ported:** the two shadow elevations of a toolbar, both none in the origin; a padding
  per side; other shapes than the full one; the room the origin adds around a content whose
  items are larger for the finger than they look, so that it lies evenly
  (`minimumInteractiveBalancedPadding`, `:1541-1546, 1937-2041`), which changes nothing for
  items that are padded equally in both directions, as icon buttons are; the custom actions
  "expand" and "collapse" for assistive technology (`:1525-1540, 2044-2058`), for which Qt
  Quick has no action; `exitAlwaysScrollBehavior`, which moves a toolbar out of the screen
  with the content that scrolls, by an offset, a decay, a snap and a drag of the toolbar
  itself (`:540-628, 722-735`); beside a button, the scrolling of a
  content that is longer than its room (`:1591, 1815`), a spring of an app's own
  (`animationSpec`, `:288, 457`) and elevations of an app's own.
- **Cost:** in a debug build, making a toolbar of three icon buttons takes some 400
  microseconds where a `Row` of the same buttons takes 350 to 375; with a leading and a
  trailing button some 650 to 670, expanded or collapsed, against 620 to 640 for a `Row` of
  five; beside a `FloatingToolbarFloatingActionButton` some 520, against 500 to 520 for a
  `Row` of the three and a `FloatingActionButton` (the toolbar's button takes some 90, the
  style's some 140). So a toolbar takes 25 to 50 microseconds more than a row, the same in
  both levels. The box and the row of a content are made with the first thing the content
  is given, the shadow of the container with the first elevation, a spring with the first
  way. A `FloatingToolbarVerticalNestedScroll` takes less than the measurement resolves, a
  microsecond.
- It is compared with the running original by `tools/compose_reference`
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)), in both
  motion schemes: the scenes with one trigger. Those in which a way is interrupted wait for
  a second trigger in that tool, so the readings of an interrupted way stay unconfirmed.
  Each scene with the reading it tests:
  - `toolbar_expand` and `toolbar_collapse`, horizontal and vertical, the container, the
    two boxes and an item of each content as tracks: the fast spatial spring on both ways,
    the sizes at the ends, that a box is longer than its content for a while with the
    expressive scheme and never shorter than nothing, and the side at which each content
    stands in its box on each way.
  - `toolbar_expand_mid_collapse`: a way out that turns back: the spring of the stiffness
    400 without a bounce, the velocity kept, and that the content keeps the side of the way
    out, without a step.
  - `toolbar_collapse_mid_expand_mid_collapse`: the second interruption: the fast spatial
    spring again, velocity kept, and the content back at the side of the way out.
  - `toolbar_collapse_mid_first_expand`, horizontal and vertical: a way in that turns to a
    way out: the fast spatial spring from the length of the moment with the velocity kept,
    the content there until the end, and in the horizontal toolbar the offset of the
    content, to the left for the leading and to the right for the trailing one, by the
    spring of the stiffness 400 from rest; `toolbar_expand_mid_collapse_mid_first_expand`,
    the offset back to none with its velocity.
  - `toolbar_expand_rtl`: that left and right in a box are those of the scene.
  - `toolbar_content_grows_mid_expand`: an item that gets longer on the way in, what the
    port takes as a new end with the velocity kept, which is not read from the origin.
  - `toolbar_fab_collapse` and `toolbar_fab_expand`, horizontal with the button at the end
    and at the start and vertical with it at the bottom and at the top, the toolbar, the
    button and an item of the content as tracks: the fast spatial spring, the sizes at the
    ends, that the whole keeps its size, that the button is smaller than 56 and larger than
    80 for a while with the expressive scheme while the toolbar stays within its length,
    which edge of each stands still, and where the content is cut.
  - `toolbar_fab_expand_mid_collapse`: that the progress keeps its velocity at a new end.
  - `toolbar_fab_collapse_rtl`: the sides in a mirrored layout.

  The deliberate differences to enter as expectations: a way begins at the change and not a
  frame later, and nothing is on whole device pixels.

#### Flexible bottom app bar

A bar at the bottom of a page whose items share its width: `FlexibleBottomAppBar`, the docked
toolbar of Material 3 Expressive, from Compose Material 3 (`AppBar.kt:1286-1388`, with the
tokens of the docked toolbar). The original has none. It is the same in both levels of the
style, and nothing of it moves.

```qml
footer: FlexibleBottomAppBar {
    id: bar

    IconButton {
        icon.name: "arrow_back"
        text: qsTr("Back")
        color: bar.contentColor
    }
    IconButton {
        icon.name: "edit"
        text: qsTr("Edit")
        color: bar.contentColor
    }
    IconButton {
        icon.name: "more_vert"
        text: qsTr("More")
        color: bar.contentColor
    }
}
```

- **The items** are the children, each at its own size, in the middle of the height
  (`:1385`). `horizontalArrangement` is `FlexibleBottomAppBar.Flexible` (the default): the
  first item at the start, the last at the end and the same room between each two, one item
  alone at the start (`FlexibleHorizontalArrangement`, `Arrangement.SpaceBetween`, `:2355`);
  or `FlexibleBottomAppBar.FlexibleFixed`: the items 32 apart, together in the middle
  (`FlexibleFixedHorizontalArrangement`, `:2360-2361`). The last item of the first
  arrangement is placed from the end, so that the shares of the width sum exactly. A
  mirrored layout turns the row round.
- **Sizes:** 64 high, or as `expandedHeight` says where that is a height (`:1299-1304,
  2352`); 16 before and after the items and nothing above and below them (`:2342-2346`); as
  wide as it is made.
- **Colors:** `containerColor` is `surfaceContainer` (`:2311-2312`), without the tint of an
  elevation (`:1309`) and without a shape; `contentColor` is `onSurface`, the content color
  of it. The bar gives its items no color, as a floating toolbar gives none: an item that is
  to have it reads it.
- **`primary`** (true by default, as with `BottomAppBar`): the bar is at the bottom of the
  window and keeps its items out of what the system covers there, at the sides and below,
  by which it is higher (`BottomAppBarDefaults.windowInsets`, `:2329-2335`).
- **`visible` of an item is the app's:** an item that an app hides has no place; a child
  without a width or without a height has none either, so a `Repeater` may make the items.
- **On `T.ToolBar`**, as `BottomAppBar`: it may be the footer of a window or a page, and is
  a tool bar for assistive technology, where the origin's has no semantics of its own. The
  inset at the bottom is counted once, by the bar, as with `BottomAppBar`; `mirrored` is the
  control's, which is `LayoutMirroring.enabled`.
  Part: `background`.
- **`BottomAppBar` is another component:** the original's bar, 80 high, which places
  nothing and takes a layout of its app. `FlexibleBottomAppBar` is Compose's newer bar, 64
  high, with its own arrangement; neither replaces the other, and an app chooses by name.
- **Otherwise than in Compose:** no number is rounded to whole device pixels. Items that do
  not fit keep their sizes and stand one after the other from the start, without room
  between them in the first arrangement and 32 apart in the second, and go beyond the end;
  the origin's row makes its children narrower first, and what its arrangements do then is
  in Compose Foundation Layout, which is not among the pinned sources and was not read.
- **Not ported:** `scrollBehavior`, by which the bar gets lower as the content scrolls and
  can be dragged (`:1295, 1331-1352, 1365-1377`); a padding and insets of an app's own
  beyond the paddings of the template; other arrangements than the two.
- **Cost:** making a bar with three icon buttons takes what a `BottomAppBar` with a `Row` of
  the same buttons takes: 385 to 420 microseconds against 377 to 422 in a debug build.
- It has no motion. Two scenes at rest of `tools/compose_reference`
  ([decision 0033](decisions/0033-compose-parts-against-the-running-original.md)) compare
  the two arrangements with the running original: `docked_space_between` and `docked_fixed`, three and five items as tracks, each
  in a bar of an odd width, for the places and for where the origin's whole pixels fall.

