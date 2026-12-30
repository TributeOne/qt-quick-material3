# Material 3 Expressive

The second level of the components: what it is, how its components move by springs, and the
table that answers for every part of the module.

Material 3 for Qt Quick: a Qt Quick Controls style, built on `QtQuick.Templates`, plus the
extra types Material 3 needs beyond Qt's controls. It is a port of the Material library of
Flutter, value by value, and is checked against images of the original. Material 3 is the
default; Material 3 Expressive is a second level that a theme switches on
(`Theme.styleVariant`), built component by component: which component has it, from which
origin, and what is open is in the table
[Material 3 Expressive coverage](#material-3-expressive-coverage)
([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)).

| Part | State |
|---|---|
| Material 3 Expressive | The switch `Theme.styleVariant`, `Theme.motionScheme` and the springs (`Springs`). `TextButton`, `FilledButton` (also `tonal`), `OutlinedButton`, `ElevatedButton`, `IconButton` (its four kinds) and `FloatingActionButton` (its four types) have their Expressive form, ported from the original: see [Components](components.md#components). `LoadingIndicator` and the shapes of that level (`MaterialShapes`, drawn by `MaterialShape`) are ported from the original too, which has them without a variant: they are the same in both levels. `MaterialButtonGroup`, the button group of that level, standard and connected, and `SplitButton`, its split button, are from Compose Material 3, which alone has them, and are the same in both levels too, as are `FloatingActionButtonMenu`, its FAB menu, with `FloatingActionButtonMenuItem` and `ToggleFloatingActionButton`, and `HorizontalFloatingToolbar` and `VerticalFloatingToolbar`, its floating toolbars, with `FloatingToolbarFloatingActionButton`, the button beside one, and `FloatingToolbarVerticalNestedScroll`, which collapses and expands one with a list that scrolls, and `FlexibleBottomAppBar`, its docked toolbar, of which nothing moves. So are `LinearWavyProgressIndicator` and `CircularWavyProgressIndicator`, its wavy progress indicators, which move by durations and curves and by no spring. `Switch` and `SwitchListTile`, `FilterChip`, `ChoiceChip` and `InputChip`, `NavigationBar`, `NavigationRail`, `Drawer`, the modal `BottomSheet`, `CheckBox`, `RadioButton` (and their list tiles), `TabBar`, `Menu`, `SnackBar`, `Tooltip`, `TextField` with `MultilineTextField`, the hint of `SearchBar`, the search view of `SearchAnchor`, the days, the years and the months of `CalendarDatePicker`, the segments of `SegmentedButton`, the text colors of `ListTile`, the dragged row of `ReorderableListView`, and the container color of `AppBar` with the snap of `SliverAppBar` move by the springs of the motion scheme, as Material's library for Jetpack Compose assigns them: see "Motion by springs with Material 3 Expressive" below this table, which also says what has no difference between the levels and what is not ported. The answer for every part of the module is in the table [Material 3 Expressive coverage](#material-3-expressive-coverage). Every other component has no Expressive form of its own yet; the buttons it holds follow the theme, the icon buttons among them (see "Every `IconButton` follows the theme" under [Components](components.md#components)), and the rest of it is drawn and moved as with `Theme.Material3` |

- **Motion by springs with Material 3 Expressive:** under `Theme.styleVariant:
  Theme.Material3Expressive` a component moves by springs where Material 3 has a duration
  and a curve. The original has the springs (`Springs`) and no component that uses them, so
  which spring moves which part of a component comes from Material's library for Jetpack
  Compose, Compose Material 3 (Apache License 2.0, the version in `cmake/SourcePin.cmake`),
  the second origin of [decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md);
  the numbers of a spring are the original's, those of `Springs` for `Theme.motionScheme`.
  A spring has no duration: a spatial spring of the expressive scheme goes a little beyond
  its end and comes back, a change on the way bends the motion without a stop, and what is
  drawn rests on the end itself. The sizes, colors and places at the ends stay the
  original's, and so does every motion that Compose does not move by its motion scheme. So
  far `Switch` (and `SwitchListTile`), `FilterChip`, `ChoiceChip`, `InputChip`, `NavigationBar`, `NavigationRail`, `Drawer`, the modal
  `BottomSheet`, `CheckBox` and `RadioButton` (and their list tiles), `TabBar`, `Menu` (and
  with it `PopupMenuButton`), `SnackBar`, `Tooltip`, `TextField` and `MultilineTextField`,
  the hint of `SearchBar`, the view of `SearchAnchor`, `TimePicker`, `CalendarDatePicker` (and `YearPicker`),
  the contents and the size of `DatePickerDialog`, `SegmentedButton`, the text colors of `ListTile`
  and the dragged row of `ReorderableListView` move so;
  each says in its entry "… with Material 3 Expressive" under
  [Components](components.md#components) what its springs are. Where Compose's
  component is built otherwise than the original's (it scales a snack bar and a
  tooltip, where the original's snack bar rises and its tooltip only fades), the spring takes the original's number that does the same work, and
  what Compose moves that the original's component does not have is not ported; each entry
  says which. A component that Material 3 Expressive brought and that has no form without a
  spring, `MaterialButtonGroup`, `SplitButton`, `FloatingActionButtonMenu` with its button or
  a floating toolbar, is the same in both levels and moves by the spring of `Theme.motionScheme` in both; with
  `Theme.Material3` and no scheme set by an app that is the standard scheme, as in the plain theme of Compose Material 3
  (`MaterialTheme.kt:178, 257`). The wavy progress indicators are components of that level
  too and the same in both, but no spring moves them: Compose Material 3 gives their wave,
  their amplitude and their indeterminate motion durations and curves
  (`WavyProgressIndicator.kt:501-512`, `ProgressIndicator.kt:930-1025`), which no motion
  scheme changes. A number that the original's geometry cannot show beyond its end is kept in
  range there, so a spring of the expressive scheme is not seen beyond it. The level and the
  scheme are read when a way begins, so a change of either holds from the next way on. A
  way that began with springs ends with them: when the level goes back to Material 3 while
  a spring is on its way, a change that comes then still bends that spring, and the
  durations of Material 3 take the component when it rests, so nothing steps. A component
  that becomes enabled or disabled has the colors of its state at once, as in Compose. With
  `Theme.Material3`, the default, every component is drawn and moves as before: no spring is
  made, and nothing is asked of the theme while a component is made. What a component of
  that level carries for the other one is small: a pointer that stays empty in the motion
  object of a switch, a chip, a destination, a check box, a radio button (with the value
  before the last change beside it) and a tab bar, and a spring that stays empty in the
  scroller of a tab bar that scrolls; in a chip a property with a binding, whether it is
  one that can be selected; some state in a `BottomSheet`; properties that stay
  empty or false in a `Menu` (six) and in each of its entries (nine), which read the level
  by one binding and by two, a `SnackBar` (four), a `Tooltip` (three), a text
  field's decoration (thirteen) and a `SearchBar` (four); handlers that ask the level and
  return: one more for the closing of a `SnackBar`, more work in those a `Menu` and a
  `Tooltip` had, six in a text field's decoration (for its focus, its text, its being
  enabled, its label, its label's color and its border's color, each run at every such
  change; the one for its being enabled also notes that state), one in a `SearchBar` for its text and a call in the one it had for its focus,
  and one in a check box's picture for its being enabled; a text field's border color is now
  computed by a function; a segment of a `SegmentedButton` has seven more properties, two
  handlers, a component and three bindings of its content that stay 0, 1 and 1, and the
  content of every button has those three numbers with a binding each for the icon's scale,
  its corner and its opacity and one more term in the place of its label; and bindings that read one more value that never changes with
  Material 3: the opacity of a `NavigationDestination`'s and a `NavigationRailDestination`'s indicator (1), the `bottomInset` of a
  `BottomSheet` (0), six of a check box's picture and a seventh that is new (the share of
  its side), the time and the opacity of a menu, the height and the opacity of a snack bar,
  the opacity of a tooltip, six of a text field's decoration with the switch of each of its
  six durations, and the hint's opacity of a search bar with the switch of its duration. A
  radio button's motion object is now a child of its picture.

  No difference between the levels, because Compose moves it without its motion scheme or
  not at all: the colors of a `Switch` (at once in Compose; the original's 300 ms stay), its
  press, hover and focus reactions and its drag; the check mark's own strokes and fade in a
  `FilterChip`, the fade of a disabled chip, the colors and the shadow of a chip (Compose's
  elevation is a tween of its own); the whole of an `ActionChip`, whose
  counterparts, Compose's assist and suggestion chip, have what is in them there or not from
  one frame to the next (`Chip.kt:3186-3231, 3355-3416`), and of a `Chip`, which has no
  counterpart there: their rooms keep the original's 150 ms; the icon of a `NavigationDestination`, which changes at
  once, its ink and its tooltip, and everything of a destination whose label is always
  shown or always hidden but the indicator and the colors; the same of a
  `NavigationRailDestination`, and the way of a `NavigationRail` between its two widths; the
  fill of a medium and a large `SliverAppBar`, which Compose changes with the collapse and not by
  its motion scheme (`AppBar.kt:2813-2819`) and which changes at once in both levels, and the fade
  of their title in the toolbar, which keeps its 500 ms; the drag of a
  `Drawer`, how it settles when a drag lets it go, and everything of a
  `NavigationDrawerDestination`, whose colors Compose changes at once; the drag of a `BottomSheet`
  under the pointer and the rule by which a drag closes it; the shrinking of a check box by
  a pixel on its way, the radial reactions of a check box and a radio button and their
  colors, and a radio button's color at a hover; the ink, the hover and the divider of a
  `TabBar`, and the pages of a `TabBarView`, which Compose's tab row does not have and
  which keep their 300 ms; the label colors and the keyboard of a `MenuItem`; the
  header and the buttons of a `DatePickerDialog`, whose texts and icon Compose changes at
  once, and the 200 ms of one in a window that is turned, for which Compose has no other
  form; the
  time a `SnackBar` stays, its action and its close icon; the times after which a `Tooltip`
  comes and goes and its place; in a text field the hover over the fill, the shake of the
  label, the fade between the helper and the error text, the cursor and the selection.
  `StandardBottomSheet`, `DraggableScrollableSheet` and `SideSheet` have no springs yet: see
  [Known differences from the original](known-differences.md#known-differences-from-the-original).

  No difference because Compose Material 3 moves the whole component without its motion
  scheme: `Slider` and `RangeSlider` (thumbs and track follow the value at once, and the sources name
  no spring of the scheme), `Dialog`, `AlertDialog` and `SimpleDialog` (Compose's dialog is
  the platform's window, which Compose Material 3 gives no animation of its own), `Badge`, `Card`,
  `Divider`, `CarouselView`, `LinearProgressIndicator` and `CircularProgressIndicator` (durations of their
  own), `ScrollBar` and `ScrollIndicator` (times of their own), and the elevation of every
  component, which Compose moves in durations of its own. `MaterialBanner`, `CircleAvatar`,
  `Autocomplete`, `ExpansionTile`, `ExpansionPanelList`, `DataTable`,
  `PaginatedDataTable`, `Stepper` and `Wrap` have no counterpart in Compose Material 3.

  Not ported, although Compose moves it by the motion scheme: the scale of a `Tooltip` and of a
  `SnackBar` as a scale (see their entries); the bending of a check mark into a dash; of
  `SearchBar` its colors and its place under a list that scrolls, which Compose has in its
  `AppBarWithSearch`, an app bar and no part of its expressive forms; of `SearchAnchor` the
  expanded forms that Compose does not mark as expressive; the container color under a list that scrolls and
  the snap of Compose's bottom bar, which the style's `BottomAppBar` does not have; the snap of a
  medium and a large `SliverAppBar` to the closer end where the finger leaves them, which the
  original's do not do (a floating one with `snap` goes on the way the finger went, at both
  levels), and the heights, the type and the subtitle of Compose's
  `MediumFlexibleTopAppBar` and `LargeFlexibleTopAppBar`, which are components of their own; the
  container shape and the elevation of Compose's list item,
  which it moves by the fast spatial spring where the item is pressed, selected or dragged
  (`ListItem.kt:1504-1505`): the original's `ListTile` has one shape and no elevation, so
  these would change its picture (what lies behind the dragged row of a `ReorderableListView` is
  a surface of its own and has them);
  the list of years of a date picker, which expands and fades over the days in Compose, a panel
  with a color of its own (`DatePicker.kt:1673-1689`), where the original's takes the place of the
  days and has no fill;
  and the springs of Compose's pull-to-refresh
  (`PullToRefresh.kt:598-601, 653-656, 791-797`), which move its own indicator's distance
  and its box, where the original's `RefreshIndicator` has another indicator with a motion
  of its own and nothing that corresponds.

### Material 3 Expressive coverage

Every part of the module that is a component has one answer here for its second level
([decision 0032](decisions/0032-material-3-expressive-as-a-second-level.md)): `ported`
(it has an Expressive form or motion; the origin is the original, `material_ui`, or Compose
Material 3), `no difference` (the origins draw and move it the same in both levels) or
`open` (an origin has an Expressive side, or the part has none to take it from, and nothing
of it is ported). A part is its directory below `src/material3`. What a row says in a few
words is told in full in the entry of the component under
[Components](components.md#components), in "Motion by springs with Material 3 Expressive"
above in this file, and under
[Known differences from the original](known-differences.md#known-differences-from-the-original). The CTest entry
`expressive/coverage` fails when a part has no row here and is not named below as no
component (`tools/expressive_coverage/check_coverage.py`).

| Part | Status | Origin, or why | Still open in it |
|---|---|---|---|
| `animatedicon` | no difference | The original has one form of it, whatever the variant, and neither it nor Compose Material 3 gives it a motion: an app moves its progress | |
| `appbar` | ported | Compose Material 3: the container color of `AppBar` and of a small `SliverAppBar` under a list that scrolls, and the snap of a floating `SliverAppBar`, move by the default effects spring. `BackButton` and `CloseButton` follow the theme as the `IconButton`s they are | Compose's `MediumFlexibleTopAppBar` and `LargeFlexibleTopAppBar`, with their own heights, type and subtitle, and the snap of such a bar to the closer end |
| `autocomplete` | no difference | No Expressive form in the original, and no counterpart in Compose Material 3: its `ExposedDropdownMenuBox` is a menu at a field. The field is a `TextField` and has the form of that one | |
| `badge` | no difference | The original has one set of defaults for it, whatever the variant, and Compose's `Badge` and `BadgedBox` read no motion scheme and move nothing (`Badge.kt`, `tokens/BadgeTokens.kt`) | |
| `bottomappbar` | open | What Compose moves of its bar under a list that scrolls, the container color and the snap, the style's `BottomAppBar` does not have | |
| `bottomsheet` | ported | Compose Material 3: the modal `BottomSheet` rises, sinks and settles by springs, with its scrim | `StandardBottomSheet`: Compose's sheet of a scaffold shows, hides and settles by springs, which would replace the physics of the framework's widget that moves it. Compose's partially expanded sheet and its predictive back |
| `buttongroup` | ported | Compose Material 3: `MaterialButtonGroup`, its `ButtonGroup`, standard and connected, with the overflow into a menu; the original has none. The same in both levels | `horizontalArrangement` but for its spacing; a menu entry and an overflow indicator of an app's own; its scenes for the comparison with the running original |
| `buttons` | ported | `material_ui`: `TextButton`, `FilledButton` (also `tonal`), `OutlinedButton`, `ElevatedButton`, `IconButton` in its four kinds and `FloatingActionButton` in its four types (regular, small, large, extended). The toggle button of that level is the original's checkable `FilledButton`, `OutlinedButton` and `ElevatedButton`: Compose's `ToggleButton` and `ElevatedToggleButton` are the same thing, with the same tokens | |
| `card` | no difference | In its three kinds: the original has no Expressive defaults for a card, and Compose moves nothing of it by its motion scheme | |
| `carousel` | no difference | The original has one form of it, whatever the variant. The carousels of Compose Material 3 are built in another way, items of one size behind a mask that moves over them, in both of its themes: they name no Expressive form and nothing of the motion scheme, and the springs of their snapping are fixed (`Carousel.kt:739, 772`) | |
| `checkbox` | ported | Compose Material 3: the mark and the colors by springs | The bending of the check into the dash |
| `chip` | ported | Compose Material 3: the two rooms of a `FilterChip`, a `ChoiceChip` and an `InputChip` and what is in them by springs. `ActionChip` and `Chip`: no difference, since Compose's assist and suggestion chips move nothing by the motion scheme and Compose has no chip that takes no tap | The shapes of the second form of Compose's filter chip, elevated filter chip and input chip, which change when it is pressed or selected: its springs are marked there as to be replaced |
| `circleavatar` | no difference | The original has one set of defaults for it, whatever the variant, and Compose Material 3 has no avatar: an avatar is there only an item an app puts into a chip or a list item | |
| `controls` | no difference | A window, a page and a text have no form and no motion of their own in either origin | |
| `datatable` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original. The check boxes, the buttons of a `PaginatedDataTable` and its menu have the forms of `CheckBox`, `IconButton` and `Menu` | |
| `datepicker` | ported | Compose Material 3: the colors of a day and a year fade by the default effects spring (`DatePicker.kt:980-1064`), and a month comes to rest by it after a swipe (`:767`, `:781`); of `DatePickerDialog` the calendar and the field change places: the calendar goes 48 upwards, the field comes from below, each by the default spatial spring, in by the default and out by the fast effects spring, and the size goes by the default spatial spring (`DatePicker.kt:1472-1535`); the original has nothing of that level for it | The list of years that expands and fades, on a panel with a color of its own; the header of 56 of Compose's calendar |
| `dialog` | no difference | Compose's dialog is the platform's window, without an animation of Compose Material 3. Its buttons follow the theme | |
| `divider` | no difference | Nothing of it moves | |
| `draggablescrollablesheet` | open | The framework's widget with its own physics; Compose's sheet of a scaffold settles by springs, which would replace those | |
| `drawer` | ported | Compose Material 3: a `Drawer` opens and closes by springs | The settling of a drawer that a drag let go, which has the original's own fling: Compose's decays or takes a tween of 256 ms, by thresholds of its own and by no spring of the scheme. Compose's dismissible and permanent drawers, and its predictive back |
| `dropdownmenu` | ported | The field and the menu have the forms of `TextField` and `Menu`, and the entries begin at 16, as in Compose's `ExposedDropdownMenu` (`ExposedDropdownMenu.kt:790-795, 1085-1086`), its counterpart, which moves nothing else by the motion scheme | |
| `expansionpanel` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original. The arrow is an `IconButton` and has the shapes of that one | |
| `expansiontile` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original | |
| `fabmenu` | ported | Compose Material 3: `FloatingActionButtonMenu`, its menu of a floating action button, with `FloatingActionButtonMenuItem` and `ToggleFloatingActionButton`; the original has none. The same in both levels | The scrolling of items that are higher than the room the menu is given; an item's and the button's content of an app's own; the button's size, corners and colors as functions of its progress; its scenes for the comparison with the running original |
| `flexiblebottomappbar` | ported | Compose Material 3: `FlexibleBottomAppBar`, its docked toolbar, whose items share its width; the original has none. The same in both levels, and without a motion | `scrollBehavior`, by which the bar gets lower as the content scrolls and is dragged; other arrangements than the two of `BottomAppBarDefaults`, and what those do with items that do not fit |
| `floatingtoolbar` | ported | Compose Material 3: `HorizontalFloatingToolbar` and `VerticalFloatingToolbar`, its floating toolbars, with a leading and a trailing content that come and go, or beside a floating action button, `FloatingToolbarFloatingActionButton`, with which they collapse into the button, and `FloatingToolbarVerticalNestedScroll`, which asks one to collapse and to expand as a list scrolls; the original has none. The same in both levels | The scrolling of a content beside a button that is longer than its room, and a spring of an app's own there; the shadow elevations, a padding per side and other shapes as arguments; the padding that balances items which are larger for the finger than they look; that a toolbar is expanded while touch exploration is on, and its custom actions; `exitAlwaysScrollBehavior`, which moves a toolbar out of the screen with a list that scrolls; its scenes for the comparison with the running original |
| `itemdelegate` | ported | Compose Material 3: the color of its text by a spring, as a `ListTile`'s | As `listtile` |
| `listtile` | ported | Compose Material 3: the colors of the title and the subtitle by a spring | The container shape and the elevation of Compose's list item where it is pressed, selected or dragged: the original's tile has one shape and no elevation |
| `loadingindicator` | ported | `material_ui`: `LoadingIndicator`, indeterminate and with a value, on its own and contained. The original has one set of defaults for it, whatever the variant, so it is the same in both levels | `containerShape`, `constraints` and the component theme; shapes that are not of `MaterialShapes` |
| `materialbanner` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original | |
| `menu` | ported | Compose Material 3: a `Menu` takes the form of its `DropdownMenuPopup` with groups (`MenuGroup`), icons, second lines and selected entries, in the standard and the vibrant colors, and is scaled and fades by springs; the original's menu has no form of that level. Compose has no menu bar: `MenuBar` and `MenuBarItem` have no difference, and their menus, those of a `MenuAnchor` and submenus take the form. For a submenu it has a place at the end of an item, used by a sample of its documentation, and no type | Compose's places of a menu beside its anchor, its sizes for a precise pointer; colors for one group; of its scenes for the comparison with the running original `item_reselect_mid_way` |
| `navigationbar` | ported | Compose Material 3: the indicator and the colors of a destination by springs | Compose's `ShortNavigationBar`, the bar it marks as the Expressive one, another component with other sizes and places |
| `navigationdrawer` | no difference | The drawer itself is the part `drawer`. Compose's item changes its colors at once, so the indicator keeps the original's 500 ms | |
| `navigationrail` | ported | Compose Material 3: the indicator and the colors of a destination by springs, the label of the chosen one too | Compose's `WideNavigationRail`, the rail it marks as the Expressive one, another component with other sizes and places, which also springs between its two widths |
| `polygon` | ported | `material_ui`: the shapes of that level, `MaterialShapes`, with `RoundedPolygon` and `Morph` for C++ code, and `MaterialShape`, an item that fills one or is on the way between two. The original has them without a variant, so they are there in both levels | The side of the original's `MaterialShapeBorder`, a stroke along the outline; shapes of an app's own in QML |
| `progress` | no difference | Durations of their own in Compose. The wavy indicators are components of their own, the part `wavyprogress`; the loading indicator is the part `loadingindicator` | |
| `radio` | ported | Compose Material 3: the dot and the colors by springs | |
| `refreshindicator` | open | Compose's pull-to-refresh moves its indicator's distance and its box by springs; the original's `RefreshIndicator` is another indicator with a motion of its own and nothing that corresponds | |
| `reorderablelistview` | ported | Compose Material 3: what lies behind the dragged row is the container of its dragged list item, with that one's color, corners and elevation, by springs, and the handle has its color. The original has one form of it, whatever the variant | The colors of the texts and icons in the dragged row, which is the app's own item, and in the comparison with the running original the elevation and the color of the container |
| `scrollbar` | no difference | Times of its own; Compose Material 3 has no scroll bar | |
| `searchbar` | ported | Compose Material 3: the hint by a spring; the search view in the two forms marked as expressive, full screen with a contained field and docked with a gap, with their springs, colors and sizes (`SearchBar.kt:616-658, 796-838`) | The two plain forms (`ExpandedFullScreenSearchBar`, `ExpandedDockedSearchBar`), which are Material 3's; the colors and the place under a list that scrolls, which belong to `AppBarWithSearch`, an app bar (`SearchBar.kt:341-590`), and not to the search bar; Android's predictive back gesture |
| `segmentedbutton` | ported | Compose Material 3: the label, the icon and the check of a segment by springs | |
| `sidesheet` | open | From Material's Android library (decision 0025); neither the original nor Compose Material 3 has a side sheet, so its springs have no origin yet, and it moves as with Material 3 | |
| `slider` | no difference | The original has no defaults of that level for `Slider` and `RangeSlider`, and Compose moves both without its motion scheme: thumbs and track follow the values at once. Its thumb that is narrower while pressed changes in one step and belongs to the look that is not ported (`Slider.kt:2752`) | |
| `snackbar` | ported | Compose Material 3: the rise and the opacity of a `SnackBar` by springs | The scale of the bar as a scale |
| `splitbutton` | ported | Compose Material 3: `SplitButton`, its `SplitButtonLayout` with the leading and the trailing button of `SplitButtonDefaults` in their four kinds and five sizes; the original has none. The same in both levels | A content of an app's own in the two buttons; shapes, colors, elevation, border and paddings as arguments of each button; its scenes for the comparison with the running original |
| `stepper` | no difference | No counterpart in Compose Material 3; the original keeps its buttons in their Material 3 form (`stepper.dart:646-650`), and so does the part | |
| `swipeablelistitem` | no difference | Its origin, Material's Android library, has no Expressive form of it. The `IconButton`s of a `ListItemRevealLayout` take the shapes and the colors of the level | |
| `switch` | ported | Compose Material 3: the thumb's place and size by a spring | |
| `tabs` | ported | Compose Material 3: the indicator, the colors and the scrolling of a `TabBar` by springs. The pages of a `TabBarView` keep their time: Compose's tab row has none | |
| `textfield` | ported | Compose Material 3: the label, the border, the hint and the prefix of `TextField` and `MultilineTextField` by springs | |
| `timepicker` | ported | Compose Material 3: `TimePicker` takes the vibrant form of its time picker, the one with shapes, its sizes, colors, corners and the bold label of AM and PM (`TimePicker.kt:684-743`, `:1454-1481`); the selector goes by the default spatial spring, the numbers fade by the default effects spring (`:3293-3308`) and the corners of AM and PM go by the fast spatial one (`ToggleButton.kt:176-181`). `material_ui` has one form of it, whatever the variant | The picker of Compose whose hour and minute scroll (`TimeScroll`), and the arrow keys on its dial |
| `tooltip` | ported | Compose Material 3: the opacity by a spring | The scale of the tooltip |
| `wavyprogress` | ported | Compose Material 3: `LinearWavyProgressIndicator` and `CircularWavyProgressIndicator`, with a value and indeterminate; the original has none. The same in both levels, and without a spring: the origin moves them by durations and curves, whatever the motion scheme | The cap, the join and the path effect of the origin's two strokes; the room the origin adds around the linear one for a screen reader; their scenes for the comparison with the running original |
| `wrap` | no difference | A layout; no counterpart in Compose Material 3 | |

The other parts are what the components are made of and what they read (the theme, the
tokens, the springs, the gestures, the ink, the shadow, the icons) and have no level of
their own; the motion of a check box and a radio button, which the two share, is answered
for by their rows. The check reads their names from the next paragraph, and nothing else
stands in it.

Not components: `accessibility`, `color`, `density`, `elevation`, `gesture`, `icons`, `ink`,
`motion`, `outline`, `reveal`, `shadow`, `shape`, `spring`, `state`, `theme`, `toggle`,
`typography`, `viewinsets`, `warmup`.

Open without a part, because the style does not have it at all: from Compose
Material 3 the new corner
shapes and sizes of that level, of which the original has none yet: its Expressive defaults
write out no corner size beyond the scale of `Shapes`. (The shapes that are no rounded
rectangles, `MaterialShapes`, are the part `polygon`.) Each enters as decision 0032 says: from the
original where it has it, else from Compose Material 3. The emphasized text styles of that
level are in `Theme.textTheme`, in both levels (see "Text" in [using.md](using.md)).
