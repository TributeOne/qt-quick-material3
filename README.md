# qt-quick-material3

Material 3 for Qt Quick: a Qt Quick Controls style, built on `QtQuick.Templates`, plus the
extra types Material 3 needs beyond Qt's controls. It is a port of the Material library of
Flutter, value by value, and is checked against images of the original. Material 3 is the
default; Material 3 Expressive is a second level that a theme switches on
(`Theme.styleVariant`), built component by component: which component has it, from which
origin, and what is open is in the table
[Material 3 Expressive coverage](#material-3-expressive-coverage)
([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)).

An app selects the style when it starts and keeps writing ordinary Qt Quick Controls:

```qml
import QtQuick
import QtQuick.Controls
import Material3

ApplicationWindow {
    width: 400
    height: 720
    visible: true

    Theme.brightness: Theme.Dark
}
```

## Status

Early: the scaffold, the foundation and the first components. Nothing is stable and nothing is packaged.

| Part | State |
|---|---|
| The style `Material3`, selected at run time | Works on macOS and, with a static Qt, in the iOS Simulator |
| Controls of the style | `ApplicationWindow`, `Page` (with the color of the theme's surface), `Label`, `TextField`, `Dialog`, `DialogButtonBox`, `Menu`, `MenuItem`, `MenuSeparator`, `ItemDelegate` (the row of a one-line `ListTile`), `CheckBox`, `RadioButton`, `Switch`, `Slider`, `TabBar`, `TabButton`, `ScrollBar`, `ScrollIndicator`. Every other control is Qt's until it is ported; see [Controls that are not ported yet](#controls-that-are-not-ported-yet) |
| Components | `TextButton`, `FilledButton`, `OutlinedButton`, `IconButton`, `FloatingActionButton`, `ListTile`, `SwitchListTile`, `CheckboxListTile`, `RadioListTile`, `ExpansionTile`, `Card`, `Divider`, `VerticalDivider`, `LinearProgressIndicator`, `CircularProgressIndicator`, `AlertDialog`, `SimpleDialog`, `SimpleDialogOption`, `BottomSheet`, `StandardBottomSheet`, `DraggableScrollableSheet`, `PopupMenuButton`, `SnackBar`, `SnackBarMessenger`, `MaterialBanner`, `SegmentedButton`, `FilterChip`, `AppBar`, `BackButton`, `CloseButton`, `BottomAppBar`, `NavigationBar`, `NavigationDestination`, `Tooltip`, `MultilineTextField`, `SelectableText`, `Wrap`, `RefreshIndicator`, `TabBarView`, `SearchBar`: extra types named like the original's widgets, see [Components](#components) |
| `Theme` (attached type) | `brightness`, `platform`, `fontFamily`, `colorSchemeSeed`, `styleVariant`, `motionScheme`, inherited down the item tree, and what follows from them: `dark`, `colorScheme`, `textTheme`, `visualDensity`, `tapTargetSize`, `minInteractiveDimension` |
| Colors | `Theme.colorScheme`: the baseline schemes, light and dark, or a scheme computed from `Theme.colorSchemeSeed`. `ElevationOverlay.applySurfaceTint()` |
| Text | `Theme.textTheme` with the fifteen styles of the type scale, `TextLeading` for the place of the glyphs in their lines |
| Tokens (singletons) | `Durations`, `Easings`, `Springs`, `Shapes`, `Elevations`, `StateLayers` |
| Material 3 Expressive | The switch `Theme.styleVariant`, `Theme.motionScheme` and the springs (`Springs`). `TextButton`, `FilledButton` (also `tonal`), `OutlinedButton`, `IconButton` (its four kinds) and `FloatingActionButton` have their Expressive form, ported from the original: see [Components](#components). `Switch` and `SwitchListTile`, `FilterChip`, `NavigationBar`, the modal `BottomSheet`, `CheckBox`, `RadioButton` (and their list tiles), `TabBar`, `Menu`, `SnackBar`, `Tooltip`, `TextField` with `MultilineTextField`, the hint of `SearchBar`, the segments of `SegmentedButton` and the text colors of `ListTile` move by the springs of the motion scheme, as Material's library for Jetpack Compose assigns them: see "Motion by springs with Material 3 Expressive" under [Components](#components), which also says what has no difference between the levels and what is not ported. The answer for every part of the module is in the table [Material 3 Expressive coverage](#material-3-expressive-coverage). Every other component has no Expressive form of its own yet; the buttons it holds follow the theme, the icon buttons among them (see "Every `IconButton` follows the theme" under [Components](#components)), and the rest of it is drawn and moved as with `Theme.Material3` |
| Components from another origin | `SwipeableListItem` with `ListItemRevealLayout`, and `SideSheet`, from Material's Android library: see [Components from another origin](#components-from-another-origin) |
| Extra types | `Icon` (the Material Icons fonts, by name), `StateLayer` (hover, focus, press and the ripple), `HoverSensor` (hover of a mouse, never of a finger), `ElevationShadow`, `Outline`, `ViewInsets` (the part of the window the on-screen keyboard covers), `CaretReveal` (keeps the line of a text input in view), `Reveal`, `ShaderWarmup` (draws once in every way of the style with the first picture) |
| Gallery | One page per subject in `examples/gallery` |

Why things are the way they are is recorded in [docs/decisions](docs/decisions/README.md).

This project is not affiliated with or endorsed by The Qt Company or Google. Qt is a
trademark of The Qt Company; Flutter and Material Design are trademarks of Google LLC.
Flutter's Material library is named here as what this project is ported from.

## Use in an app

Add the repository at a commit and link the one target. It is a static library with a
static QML plugin; linking it registers the plugin, on every platform, with a static Qt as
well.

```cmake
include(FetchContent)
FetchContent_Declare(material3
    GIT_REPOSITORY https://github.com/TributeOne/qt-quick-material3
    GIT_TAG <commit>
)
FetchContent_MakeAvailable(material3)

target_link_libraries(myapp PRIVATE Material3::Material3)
```

`add_subdirectory(qt-quick-material3)` works the same way. Inside another project the
tests, the gallery and the comparison tool are not built. The build needs Qt Quick
Controls, Qt Quick Shapes, Qt Quick Layouts and, as a tool only, Qt Shader Tools.

Select the style before the app loads its QML:

```cpp
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle("Material3");
    // ...
}
```

Letters and icons have colored edges where Qt Quick smooths text by subpixels, as it does with
Metal on iOS. The original smooths them in gray. An app gets that with a setting of Qt for the
whole process, made before the first window (Qt 6.11.3: `qsgdefaultcontext.cpp`; it is not in
Qt's documentation), which the style cannot make for it:

```cpp
qputenv("QSG_DISTANCEFIELD_ANTIALIASING", "gray");
```

In QML, `import QtQuick.Controls` gives the controls and `import Material3` the attached
type `Theme`, the singletons and the extra types.

For tooling (qmllint, the QML language server), the import path of the module in the build
tree is the CMake variable `MATERIAL3_QML_IMPORT_PATH`. A QML module of the app that is
defined with `qt_add_qml_module` can name the target instead, `DEPENDENCIES TARGET
Material3`, as the gallery does.

### Theme

`Theme` is set on a window or an item and holds for it and everything below it, until an
item below sets its own. Assigning `undefined` to a property makes it follow the parent
again.

```qml
ApplicationWindow {
    Theme.brightness: Theme.Dark
    Theme.colorSchemeSeed: "#4285f4"

    Rectangle {
        color: Theme.colorScheme.primaryContainer
    }
}
```

What an app sets:

| Property | Meaning |
|---|---|
| `Theme.brightness` | `Theme.System` (the default: the system's color scheme, followed while the app runs), `Theme.Light`, `Theme.Dark` |
| `Theme.platform` | Whose conventions the controls follow: `Theme.Android`, `Theme.Fuchsia`, `Theme.IOS`, `Theme.Linux`, `Theme.MacOS`, `Theme.Windows`. Default: the platform the app runs on |
| `Theme.fontFamily` | The font family. Default empty: the platform's own |
| `Theme.colorSchemeSeed` | A color to compute the color scheme from. Default unset: the fixed baseline scheme |
| `Theme.textScale` | How large text is drawn: the factor of the original's linear `TextScaler`, which an app there has from its `MediaQuery`. Default 1. It scales `Theme.textTheme` (see [Text](#text)). A value that is not finite, below 0 or above 100 is refused with a warning, and the value stays. Qt reports no text scale of the system: an app that follows one sets it here (decision 0026) |
| `Theme.nativeTracking` | Whether text in Apple's system font is spaced as native apps space it: the font's own tracking once and none of the letter spacing of Material 3. Default `false`: the original's spacing. Only where the first family of the text theme is the system font, `.AppleSystemUIFont`: the platform's own on iOS and macOS, or that name set as `Theme.fontFamily`, which then also draws the font's own optical size. Other families keep the original's spacing (see [Text](#text), decision 0029) |
| `Theme.nativeLineHeight` | Whether text in Apple's system font has the lines of native text views: the font's own line height (ascent, descent and leading) for the size it is drawn at, rounded to whole pixels, in place of the multiple of Material 3 (bodyLarge 19 pixels on macOS instead of 24). Default `false`: the original's lines. Only where the first family of the text theme is the system font, `.AppleSystemUIFont`, as with `Theme.nativeTracking`, and apart from it: either can be set alone. Other families keep the original's lines (see [Text](#text), decision 0030) |
| `Theme.visualDensity` | How compact the controls are, `horizontal` and `vertical` from -4 to 4, with `baseSizeAdjustment` and the functions `adjustedWidth(width)` and `adjustedHeight(height)` for a control's smallest size. Set by name, `"standard"`, `"comfortable"` or `"compact"`, or by its numbers, `({ horizontal: -1, vertical: -1 })` (a number left out is 0; one outside -4 to 4 is moved to the nearer bound, with a warning; a name that is none of these is refused with a warning, and the density stays). Not set, or reset: the platform's, 0 on Android, Fuchsia and iOS, -2 on Linux, macOS and Windows, as the original's `ThemeData` takes it when none is given |
| `Theme.tapTargetSize` | `Theme.Padded` (a small control takes taps in at least `Theme.minInteractiveDimension` in both directions) or `Theme.ShrinkWrap`. Not set, or reset: the platform's, `Theme.Padded` on Android, Fuchsia and iOS, `Theme.ShrinkWrap` on Linux, macOS and Windows |
| `Theme.selectionControls` | Whose handles, menu and magnifier a selection in `TextField`, `MultilineTextField` and `SelectableText` has: `Theme.PlatformControls` (the default: the platform's own, as Qt's plugin for iOS shows them) or `Theme.StyleControls` (the style's). With `Theme.StyleControls` the style draws the original's parts, chosen by `Theme.platform` as the original chooses them (decisions 0023, 0024): on iOS the Cupertino ones, its handles, its toolbar with Cut, Copy, Paste, Select All and Share..., and its magnifier, or the system's edit menu and loupe where a tool shows them (`Theme.selectionMenu`, `Theme.selectionLoupe`); on Android the Material handles and the toolbar with Cut, Copy, Paste, Share and Select all; on Fuchsia the handles and the desktop menu with the same buttons; on Linux and Windows the desktop menu and no handles; on macOS the Cupertino desktop menu, or the system's where a tool shows it (`Theme.selectionMenu`), no handles, and the mouse of NSTextField and NSTextView with the original's of macOS (Shift selects from the anchor, a secondary click in a field of one line without the focus selects all of it, a drag from a double click goes word by word, a drag held beyond the field's edge scrolls on). A finger or a stylus shows them with the gestures of the platform (a tap, a double tap, a long press), the menu at the middle of the selection's top; a secondary click of a mouse or a touchpad shows the toolbar or the menu at the pointer. While a handle is dragged and while a long press is held, the magnifier shows on Android and iOS (not on Fuchsia, as in the original; on iOS the tool's loupe first), and a long press that moves selects word by word, or on iOS in a field that can be edited moves the cursor, which floats with the finger as in the original. A change takes the style's parts away at once; the platform's own follow from the next focus. With `Theme.StyleControls` the fields' `inputMethodHints` also have `Qt.ImhNoTextHandles` and `Qt.ImhNoEditMenu`, which the platform reads; the app's own hints stay, also from a binding. Not from the original's `ThemeData`, which chooses them per field |
| `Theme.selectionLook` | Which family the parts of `Theme.StyleControls` are drawn in: `Theme.PlatformLook` (the default: the original's family of the platform, as described above) or `Theme.MaterialLook` (the Material parts on every platform: the drop handles, also the one of a cursor, the toolbar with the Material labels, the magnifier, and on macOS the Material desktop menu; `Theme.selectionMenu` and `Theme.selectionLoupe` are not asked). What a finger or a mouse does on the text stays the platform's: on iOS a long press in a field that can be edited still moves the cursor and selects no word, a double tap selects the word, the text scrolls at the edge, and the cursor keeps its look; on macOS the mouse keeps its rules. Only with `Theme.StyleControls`. Not from the original's `ThemeData`, which chooses the parts by the platform. Inherited like `Theme.selectionControls` |
| `Theme.selectionMenu` | A tool from outside that shows the system's edit menu for a selection of `Theme.StyleControls` on iOS, where the original shows it, in a field that can be edited, and the system's context menu on macOS, for every text, at the pointer of a secondary click (the rectangle is empty there); `null` (the default): the style's toolbar. The style calls it by name: it reads `supported` before every opening and calls `show(item, rect, actions, text)` with the editor, the selection's box in its coordinates, the actions (`"cut"`, `"copy"`, `"paste"`, `"select"`, `"selectAll"`, `"lookUp"`, `"share"`) in their order, Look Up for a selection that is not empty as in the original's system menu, Select for the cursor in a text that is not empty and not hidden on iOS, which selects the word that ends or starts at the cursor, as UIKit's (the original's system menu has none; a tool that has no such entry may leave it out), and the selected text, and `hide()` when the toolbar would go; a `show()` that returns `false` leaves it to the style's toolbar. The tool says the choice with its signal `triggered(action, text)` (for `"paste"` a text that is not empty is pasted instead of the clipboard's) and a close by the system with `closed()`. Inherited like `Theme.selectionControls`; decision 0024 |
| `Theme.selectionLoupe` | A tool from outside that shows the system's loupe for a selection of `Theme.StyleControls` on iOS; `null` (the default): the style's magnifier. The style calls it by name, where its magnifier would show: it reads `supported`, then calls `begin(item, point, caretRect, tracksCaret)` with the editor (a `false` leaves it to the style's magnifier), `move(point, caretRect, tracksCaret)` with every move of the finger, `tracksCaret` always true and the caret the snapped one, never empty, so that it stays on the caret's line, and `end()`, the finger and the caret (the caret of iOS: the line and 2 more) in the editor's coordinates. Inherited like `Theme.selectionControls`; decision 0024 |
| `Theme.selectionShare` | Whether the toolbar of `Theme.StyleControls` offers Share, on Android and iOS, where the original does. Default `false`. Qt has no way to share a text: the control (`TextField`, `MultilineTextField`, `SelectableText`) emits its signal `shareRequested(text)` with the selected text, and an app that shares it (with a share sheet of the platform's, through code of its own) sets this to `true`; the toolbar stays. The original always offers it there. Inherited like `Theme.selectionControls` |
| `Theme.styleVariant` | Which level of Material 3 the components have: `Theme.Material3` (the default) or `Theme.Material3Expressive`, the original's `StyleVariant`. The original has the variant per kind of component, on each component theme; here it is one input of `Theme`, set on a window or on any item for what lies below it. With `Theme.Material3` every component is what it is without the property. Material 3 Expressive is built component by component (decision 0032), and the original marks it as under development: a component may change with a later version |
| `Theme.motionScheme` | Which of the two sets of springs moves the components of `Theme.Material3Expressive`: `Theme.ExpressiveMotion` (the default: they overshoot and bounce into place) or `Theme.StandardMotion` (they ease into place with little bounce). No effect with `Theme.Material3`, whose components move by durations and curves. Not a property of the original, which has both sets and nothing that chooses between them. See `Springs` under [Singletons](#singletons) |

What follows from that, read-only:

| Property | Meaning |
|---|---|
| `Theme.dark` | Whether the brightness in effect is dark |
| `Theme.colorScheme` | The colors in effect, one property per role: `Theme.colorScheme.primary`, `Theme.colorScheme.onPrimary`, `Theme.colorScheme.surface`, ... and `Theme.colorScheme.brightness` (`Theme.Light` or `Theme.Dark`) |
| `Theme.disabledColor` | Black or white at 38 %: the texts and icons of a list tile that cannot be used, for rows of an app's own |
| `Theme.textTheme` | The text styles in effect, one property per style: `displayLarge`, `displayMedium`, `displaySmall`, `headlineLarge`, `headlineMedium`, `headlineSmall`, `titleLarge`, `titleMedium`, `titleSmall`, `bodyLarge`, `bodyMedium`, `bodySmall`, `labelLarge`, `labelMedium`, `labelSmall`. Each has `font` (family, pixel size, weight, letter spacing), `color`, `pixelLineHeight` (the height of a line in pixels), `lineHeight` (the same as a multiple of the font size), the numbers `fontSize`, `fontWeight`, `letterSpacing` and `textScale`, the scale it is drawn at, `nativeTracking`, whether native tracking is in effect, and `nativeLineHeight`, whether native lines are |
| `Theme.minInteractiveDimension` | 48, the smallest width and height of what takes taps when `tapTargetSize` is `Theme.Padded` |

A popup gets its theme from its parent item (`Popup.parent`, by default the item that
declares it), before and after it opens, so what it shows has the theme of the place it
is declared from the first frame on. With `parent: Overlay.overlay`, or no parent, it gets
the window's. A popup that is to differ sets `Theme` on itself:

```qml
Popup {
    Theme.brightness: Theme.Dark
}
```

### Safe area

On a phone the screen has insets: the status bar or the camera at the top, the home
indicator at the bottom. Qt keeps a window out of them unless the window asks for the whole
screen, and that is the app's decision, so the style never sets it. An app that wants its
pages under the home indicator and its app bar's color under the status bar, as the
original's apps have them, says so:

```qml
ApplicationWindow {
    id: window

    // not on the desktop, where it puts the content under the title bar
    flags: Qt.platform.os === "ios" || Qt.platform.os === "android"
           ? Qt.Window | Qt.ExpandedClientAreaHint : Qt.Window
    // the page goes to the edges; by default the window pads itself with the insets. The one at
    // the top stays Qt's here: it is the height of the header
    leftPadding: 0
    rightPadding: 0
    bottomPadding: 0

    header: AppBar { title: qsTr("Songs") }

    ListView {
        anchors.fill: parent
        // the last row can be scrolled out from under the home indicator
        bottomMargin: window.contentItem.SafeArea.margins.bottom
    }
}
```

`AppBar` (while `primary`), `Dialog`, `Menu` and `SnackBar` keep their content out of the
insets themselves, `BottomSheet` with `useSafeArea` those at the top and the sides; its
content minds the one at the bottom. An `AppBar` takes the window's insets wherever it is:
a bar that is not at the window's top has `primary: false`. A `BottomAppBar` and a
`NavigationBar` do the same at the lower edge.

A bar takes the insets at the sides too. One that lies in the window's content and not in its
`header` or `footer`, in a page of a stack for example, needs a window without paddings: else
the window moves the bar out of the inset, the bar moves its content out of it once more, and
its color ends beside the inset. So such an app sets all four paddings to 0. With a `header`
the `topPadding` stays as it is, with a `footer` the `bottomPadding`: Qt gives them the height
of the bar, and with 0 the content begins behind it. What else lies at the sides, a list for
example, minds the insets there itself, on a phone that lies on its side.

The text of the status bar then lies over the app bar. Its color follows the color scheme of
the application and not `Theme.brightness`: an app that sets a brightness of its own sets
`Application.styleHints.colorScheme` with it (`Qt.Light`, `Qt.Dark`, or `Qt.Unknown` for the
system's). That holds for the whole app; a single page cannot have another one.

### The on-screen keyboard

A `TextField` keeps the line being edited in view by itself, as the original's does: at the
focus and while the user types, every `Flickable` around it scrolls in 100 ms until the line
shows with `scrollPadding` (20) above and below, above the keyboard too, and it stays there
while the keyboard comes up. A field that shows already moves nothing, and a drag of the user
wins. The page has one thing to do: give its `Flickable` (a `ListView`, a `GridView`) room at
the end for what the keyboard covers of it, else its last fields cannot come up that far.

```qml
Flickable {
    anchors.fill: parent
    contentHeight: form.height
    // for a page that reaches down to the window's lower edge; the larger of the two where
    // it also leaves room for the home indicator
    bottomMargin: ViewInsets.bottom

    Column {
        id: form

        TextField { labelText: qsTr("Name") }
        TextField { labelText: qsTr("Town") }
    }
}
```

A page that ends above the keyboard by itself needs no margin, and neither does a `Dialog`.
What `bottomMargin` covers counts as not shown, so the two are never added up.

A `MultilineTextField` does it too. Qt's own inputs, a `TextArea` say, get the same with a
`CaretReveal`:

```qml
TextArea {
    id: notes

    CaretReveal {
        input: notes
    }
}
```

A `TextArea` with a `Flickable` of its own (`TextArea.flickable`) takes `scrollPadding: 0`:
Qt keeps its cursor in view while the user types, up to the edge, and `CaretReveal` adds the
keyboard.

`revealEnabled: false`, on the field or on `CaretReveal`, stops it, for an app that wants to
show something else first, an error text say. `Reveal.offset(flickable, top, bottom)` gives
the `contentY` at which such a part shows, above the keyboard as well.

On iOS Qt also moves the whole window up so that the cursor is above the keyboard, and it
does not notice that the page has scrolled (Qt 6.11.3: `qiosinputcontext.mm:441-501`,
`680`). The two add up: the field ends too high, by up to the height of the keyboard. On a
page it stays there while the user types, until the keyboard goes or Qt moves the window
anew; in a bottom sheet it comes down with the first letter (seen in the Simulator of iOS
17.5). Qt has no switch for it, and having it look again once the page has scrolled is no way
out: the whole window then goes up and down again, for almost a second. An app either keeps
Qt from moving the window with native code of its own, which is how it was tried, or it
leaves it to Qt with `revealEnabled: false` on iOS, which should do but has not been tried.

### The first picture

The first time a window draws something in a new way, the graphics API builds a pipeline from
the source of its shaders, in the middle of that picture. With Metal on a Mac that took some 20
to 80 ms each time, at the first press, the first dialog, the first text field. The system
keeps what it has built for later starts. One line in the window draws every way of the style
once with the first picture, which the user waits for anyway:

```qml
ApplicationWindow {
    ShaderWarmup { }
    // ...
}
```

It belongs directly into the window that the app shows first: not into a page, a `Loader` or
anything else that is made later, whose first picture it would hold up in front of the user. What
the window shows then does not matter. An app that begins with an empty window and fills it when
its data is there has the line in the same place, since it goes by the window's first picture and
not by its content. On iOS the launch screen stays until that picture is there, so the app seems to
start later, by the time of all the pipelines together at the first start and by next to nothing
after that; an app that shows its window late (`visible: false`) pays when it shows it.

What it draws lies outside of the window and below everything; focus, pointer and
assistive technology do not find it, and it is gone when the picture is done. On the software
renderer it makes nothing. Where the system knows all the pipelines, it added 33 million
instructions to the start of the gallery, 1.5 % of them (Qt 6.11.3, macOS, release); the first
time, the first picture takes as long as all the pipelines together. On an iPhone with none of them
built yet it came 0.2 to 0.3 s later; the first pull at a `RefreshIndicator` then showed after
70 to 75 ms and not after 175 to 185, the first dialog after 60 to 66 and not 112 to 115, as at
any later start (two starts each). With all of them built, the first picture came after 220 ms with
it and 216 without (five starts each).

It knows the ways of the style only: what an app draws in ways of its own (a `ShaderEffect`, a
clip that is turned, images) is the app's to warm up. `tools/pipelines` checks that nothing of
the style is missing ([its README](tools/pipelines/README.md)).

### Text

A `Label` has the theme's color for text and, in an `ApplicationWindow` of this style, the
style `bodyMedium`, because the window carries that font and controls and popups inherit a
window's font. Another style is set as a whole, with its line height beside it:

```qml
Label {
    text: qsTr("Title")
    font: Theme.textTheme.titleLarge.font
    lineHeight: Theme.textTheme.titleLarge.pixelLineHeight
}
```

- A plain `Text` item inherits nothing in Qt Quick, neither the window's font nor a color:
  use `Label`, or set `font`, `color`, `lineHeightMode: Text.FixedHeight` and `lineHeight`
  (the style's `pixelLineHeight`) on the `Text` from a style of `Theme.textTheme`, and the
  paddings `TextLeading.topPadding(font, lineHeight, verticalAlignment)` and
  `TextLeading.bottomPadding(font, lineHeight, verticalAlignment)`, which put the glyphs
  in the middle of their line as `Label` has them.
- Another size or weight is a style too, as with the original's `copyWith`:
  `font: Theme.textTheme.headlineSmall.copyWith(40, Font.Bold).font`. Do not set only
  `font.pixelSize`: the system font of iOS and macOS has a spacing of its own for every size,
  which the original does not draw and Qt 6.11.3 draws twice. The styles take it away in
  `font.letterSpacing`, for their size. A text with a font of its own keeps Qt's spacing.
- A line is a whole number of pixels high, as in the source: 20 for `bodyMedium`. A
  `Label` that only sets its own `font.pixelSize` keeps the multiple of `bodyMedium`, 1.43,
  rounded: 29 pixels at the size 20.
- `Theme.textScale` scales the styles of `Theme.textTheme` as the original's `TextScaler`
  scales its text: the font size and nothing else. A style keeps the original's number in
  `fontSize` and has the scale in `textScale`; its `font` has the scaled size, rounded to whole
  pixels (`titleLarge` at 1.3: 28.6, drawn at 29), and its `pixelLineHeight` is the scaled size
  before that rounding times the multiple, rounded as every line (36.32, a line of 36). The
  letter spacing is not scaled, as in the original; the spacing of the system font of iOS and
  macOS is taken away for the size the font is drawn at, the scaled one. `copyWith(...)` takes
  the unscaled size, as `fontSize` is, and keeps the style's scale.
- `Theme.nativeTracking: true` spaces the system font of iOS and macOS as native apps do: the
  font's own tracking for the drawn size once, and none of the letter spacing of Material 3
  (bodyLarge's "Supporting text" 112.41 pixels wide instead of 124.59). `letterSpacing` stays
  the original's number; a spacing given to `copyWith(size, weight, letterSpacing)` is drawn on
  top. The large styles keep the original's pinned optical size (decision 0029).
- `Theme.nativeLineHeight: true` gives the system font of iOS and macOS the lines of native
  text views: `pixelLineHeight` is the font's own line height for the drawn size, rounded to
  whole pixels (on macOS bodyLarge 19 instead of 24, bodyMedium 16 instead of 20), and the
  glyphs stand in the middle of it. `lineHeight` and `fontSize` stay the original's numbers;
  `copyWith(...)`, `clampTextScale(...)` and `pixelLineHeightFor(size)` give the line of their
  own size. A `SelectableText` whose `lineHeight` is the multiple of a style has that style's
  line too, the font's own. A `ListTile` keeps its height and draws its texts closer together
  (title top to subtitle top 19 instead of 24 in a tile 64 high), and the texts of a tile of
  two lines keep their place against its middle at every vertical density, where the
  original's baseline targets move them a pixel per step of density, lower below 0 and
  higher above it; what takes its height
  from its lines, a text field, a dialog, a snack bar, gets lower (decision 0030).
- A part that the original limits to a largest scale clamps the style:
  `Theme.textTheme.titleLarge.clampTextScale(1.34)`, or `clampTextScale(min, max)`, is the same
  style with its scale clamped into the range, as the original's `TextScaler.clamp`. A text
  that is set in a font of its own, and not from a style, is not scaled.
- The controls clamp where the original does: the title of `AppBar` (also a `titleContent`,
  whose `Theme.textScale` is clamped) at 1.34, the labels of `NavigationBar` and the text of a
  `Slider`'s value indicator at 1.3, the text of `MaterialBanner` and its one action beside it
  at 1.5. What follows the scale beyond the text, as in the original: the default paddings and
  the gap to the icon of `TextButton`, `FilledButton`, `OutlinedButton` and the segments of
  `SegmentedButton` (the original's `ButtonStyleButton.scaledPadding`); the padding beside the
  label of a `FilterChip`, 8 that become 4 at 2, and the square of its avatar and its check
  mark, which is as high as its line, as is the room of its delete icon; the paddings to the
  sides
  and at the top of a dialog, a third at 2 and above; the room for the floated label of a
  `TextField` with an underline; the measure of a `SnackBar`'s action. The texts of the
  selection's toolbars and of `Tooltip` scale without a clamp (decision 0026).
- The texts inside the controls begin at the start of the layout, as the source's do: at the
  left, or at the right with `LayoutMirroring`. A `Label` of your own goes by its letters, as
  every text in Qt Quick; `horizontalAlignment: Text.AlignLeft` makes it go by the layout.
- `Theme.fontFamily` reaches inherited fonts when it is set on the window. Set further
  down it changes `Theme.textTheme` there, and with it everything that reads a style from
  the text theme, but not the font a control inherits from the window.
- The families are the source's: Roboto on Android, Fuchsia and Linux (Linux with the
  fallbacks Ubuntu, Adwaita Sans, Cantarell, DejaVu Sans, Liberation Sans, Arial), Segoe UI
  on Windows, the system's font on iOS and macOS. The library ships no text font. Android
  has Roboto; an app that selects one of these platforms on another system adds the family
  itself (`QFontDatabase::addApplicationFont()`), or the text is drawn in a font Qt picks.

### Singletons

| Singleton | What |
|---|---|
| `Durations` | The durations of Material 3 in milliseconds, `short1` to `extralong4`, as the `duration` of an animation takes them |
| `Springs` | The springs of Material 3 Expressive, each a value with `mass`, `stiffness` and `damping` (the damping coefficient): `standardDefaultSpatial`, `standardFastSpatial`, `standardSlowSpatial`, `standardDefaultEffects`, `standardFastEffects`, `standardSlowEffects`, and the same six beginning with `expressive`. Spatial springs move a position, a size, a rotation or a corner radius, effects springs a color or an opacity, which must not overshoot. `Springs.spring(scheme, role)` gives the spring of a role (`Springs.DefaultSpatial`, `Springs.FastSpatial`, `Springs.SlowSpatial`, `Springs.DefaultEffects`, `Springs.FastEffects`, `Springs.SlowEffects`) under a motion scheme: `Springs.spring(Theme.motionScheme, Springs.FastSpatial)`. They are the numbers of the original's spring simulation and not values for Qt Quick's `SpringAnimation`, whose `spring` and `damping` are other quantities (useful from 0 to 5 and from 0 to 1) |
| `Easings` | The easing curves: `standard`, `standardAccelerate`, `standardDecelerate`, `emphasizedAccelerate`, `emphasizedDecelerate`, `linear`, `legacy`, `legacyAccelerate`, `legacyDecelerate`, each a list for `easing.bezierCurve` |
| `Shapes` | The corner radii of the shape scale: `none`, `extraSmall`, `small`, `medium`, `large`, `extraLarge`, `full`, and `extraSmallTop`, `extraLargeTop`, `largeStart`, `largeEnd` for shapes that round two corners |
| `Elevations` | The elevation levels, `level0` to `level5` |
| `StateLayers` | The opacities of the state layer (`hoverOpacity`, `focusOpacity`, `pressedOpacity`) and of disabled parts (`disabledContentOpacity`, `disabledContainerOpacity`) |
| `ElevationOverlay` | `applySurfaceTint(color, surfaceTint, elevation)`: a surface color with the tint of its elevation |
| `TextLeading` | `pixelLineHeight(fontSize, lineHeight)`, `topPadding(...)` and `bottomPadding(...)`: what a `Text` item needs to lay out its lines as the source does (see [Text](#text)) |
| `ViewInsets` | `bottom`: the height of the lower part of the window that the on-screen keyboard covers, 0 without one (always on the desktop); the source's `MediaQuery.viewInsetsOf(context).bottom`. Content that has to stay above the keyboard, in a `BottomSheet` say, pads itself with it, as in the source; it is not animated. By default it follows Qt's report of the keyboard; an app that knows the keyboard better assigns its own value, which holds until it assigns `undefined` |
| `Reveal` | `offset(flickable, top, bottom)`: the `contentY` at which that part of a `Flickable`'s content shows, above the keyboard too; the nearest one, and the present one when it shows already |

```qml
NumberAnimation {
    duration: Durations.medium2
    easing.type: Easing.BezierSpline
    easing.bezierCurve: Easings.standard
}
```

### Items

`Icon` draws an icon of the Material Icons fonts by its name, the identifier of the
constant in the source's class `Icons`. Properties: `name`, `size` (24), `color`, and the
read-only `valid`.

```qml
Icon {
    name: "play_arrow"
}
```

The names are the original's, all 8,825. The fonts are those of
[Material Design icons](https://github.com/google/material-design-icons), not the font
file the original ships, and 39 names are drawn differently from the original because
no font there has the original's drawing: 25 slightly and 14 clearly, among them
`settings`, `account_balance`, `bed`, `kitchen`, `desktop_mac` and `desktop_windows`. The
list is [tools/icons/differing.txt](tools/icons/differing.txt); the reasons are in
[decision 0014](docs/decisions/0014-icon-fonts-from-material-design-icons.md).

`StateLayer` is what a control puts over its container to show that it is hovered, focused
or pressed, with the ripple. It is given the container's shape, the color of the control's
content and the control's states (`hovered`, `focused`, `pressed`, `pressX`, `pressY`;
`cancel()` for a press that was given up).

```qml
background: Rectangle {
    radius: Shapes.full
    color: control.Theme.colorScheme.primary

    StateLayer {
        anchors.fill: parent
        radius: parent.radius
        color: control.Theme.colorScheme.onPrimary
        hovered: sensor.hovered
        focused: control.visualFocus
        pressed: control.down
        pressX: control.pressX
        pressY: control.pressY
    }
}
```

`hovered` comes from a `HoverSensor`, a child of the control (`HoverSensor { id: sensor }`,
without anchors: it always watches its whole parent), not from the control's own `hovered`,
which turns true under a finger too. The sensor is true while a mouse pointer is over the
control, on every platform, and never for a finger: from the moment one goes down nothing is
hovered until a mouse moves. It is passive (the control keeps its presses, clicks and hover,
and so do the items in it) and false while the control is disabled.

The ripple has the layer's color unless it gets its own: `rippleColor` defaults to `color`.
A component whose original paints the splash in a color of its own sets it; the ripple's
opacity is `pressedOpacity` as a share of the alpha of `rippleColor`. Colors that carry
their alpha themselves, as the theme's legacy ink colors do, go with an opacity of 1:

```qml
StateLayer {
    color: "#66bcbcbc"          // the pressed highlight
    rippleColor: "#66c8c8c8"    // the splash
    pressedOpacity: 1
}
```

`Outline` draws the outline of a rounded rectangle as the original's outlined buttons and
text fields have it: a stroke inside the item's box, no fill, with an optional gap in the
top edge for a floating label. `radius` (or a radius per corner) is the outer radius,
`strokeWidth` may be fractional and animated, `gapStart` and `gapExtent` are in pixels from
the item's left edge. A `strokeWidth` of 0 draws nothing.

```qml
Outline {
    anchors.fill: parent
    radius: 4
    strokeWidth: field.activeFocus ? 2 : 1
    color: field.activeFocus ? Theme.colorScheme.primary : Theme.colorScheme.outline
    gapStart: 12
    gapExtent: 38.861
}
```

The original's renderer strokes the corners wider than their geometry, with straight
pieces along the arc; `Outline` covers its pixels the same way, so that its edges match
the reference images (`src/material3/outline/outlinecoverage.h`).

`ElevationShadow` is the shadow of a surface at an elevation. It lies behind the surface,
fills it and is given its shape (`radius` or a radius per corner), the `elevation` and the
shadow `color`.

```qml
ElevationShadow {
    anchors.fill: surface
    radius: surface.radius
    elevation: Elevations.level3
    color: Theme.colorScheme.shadow
}
```

The module also registers `IconData`, `InkFeatures` and `ShadowLayers`. They are the
insides of the three items, not for apps, and may change at any time.

### Components

The components are extra types of `import Material3`, named like the widgets of the
original and built on Qt's templates, so they behave like Qt's controls: `clicked()`,
`enabled`, `text`, `icon.name`, `checked`, focus and keyboard are Qt's. Every other
property has the original's name, meaning and default
([decision 0015](docs/decisions/0015-extra-types-named-after-the-original.md)). Each file
documents its properties and names the lines of the source its values come from.

```qml
import QtQuick
import Material3

Column {
    FilledButton { text: qsTr("Save"); icon.name: "add"; onClicked: console.log("save") }
    FilledButton { text: qsTr("Later"); tonal: true }
    OutlinedButton { text: qsTr("Cancel") }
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
  A label too long for its button wraps into lines and the button grows, as in the
  original; `elide: Text.ElideRight` on `TextButton`, `FilledButton` or `OutlinedButton`
  makes it one line ending in an ellipsis instead. Their icon stands before the label;
  `iconAlignment: TextButton.End` (`FilledButton.End`, `OutlinedButton.End`), the original's
  `IconAlignment.end`, puts it after the label, with the paddings unchanged.
- **TextButton, FilledButton, OutlinedButton with Material 3 Expressive:** under
  `Theme.styleVariant: Theme.Material3Expressive` the three have the original's Expressive
  defaults (origin: `material_ui`, `generated/text_button_defaults_m3e.g.dart`,
  `filled_button_defaults_m3e.g.dart`, `filled_tonal_button_defaults_m3e.g.dart`,
  `outlined_button_defaults_m3e.g.dart`). With `Theme.Material3` none of the following has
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
  - `checkable` makes a `FilledButton` or an `OutlinedButton` a toggle button, the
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
    it too; a `FilledButton` has no shadow under a mouse; an `OutlinedButton` has its label
    in `onSurfaceVariant` and its outline in `outlineVariant` in every state, 1, 1, 1, 2 or
    3 wide by the size. The properties for colors hold as with Material 3.
  - Which buttons inside other components follow the theme: the buttons of a
    `DialogButtonBox` and the action of a `SnackBar` do, as in the original. The segments of
    a `SegmentedButton` and the buttons of the toolbars of a text selection stay Material 3,
    as the original keeps them.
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
    `PopupMenuButton` keeps its padding of 8 and its icon of 24 in every `sizeVariant`, as
    the original gives them to its button itself: only the container's minimum size
    follows the variant (40 by 40 up to small, 96 by 96 for large). In a
    `ListItemRevealLayout`, which has no Expressive form in its origin, a button of the
    default size keeps the measures it has there with Material 3 in both levels, the icon
    of 20 and a container that is not padded to 48 on the desktop, and takes only the
    shapes and the colors; a button with another `sizeVariant` or `iconButtonWidth` is the
    app's and measures what the level gives it.
- **FloatingActionButton with Material 3 Expressive:** the original then builds the button
  on its `ButtonStyleButton` with Expressive defaults (origin: `material_ui`,
  `generated/fab_defaults_m3e.g.dart`). The padding is 16 at both ends, with and without an
  icon, where Material 3 has 20, and 16 before an icon; the label has the text style
  `titleMedium`; the state layer is the foreground color, the app's `foregroundColor` too,
  at 10 % while pressed, 8 % while hovered and 10 % while focused, and the press has no
  second color under its ripple; the shadow has the color scheme's `shadow`; the icon's
  color follows a change over 200 ms as the label's does. The height of 56, the corners of
  16 in every state, the elevations, the tap target of the theme and the look of a disabled
  button are those of Material 3. It has no `sizeVariant` and no `shapeVariant`: the
  original's has neither.
- **FloatingActionButton:** the original's extended form, `icon.name` with `text` or a
  `text` alone, 56 high on every platform, with a shadow that a mouse raises. Its label is
  one line whatever the width, and a disabled one looks like an enabled one, as in the
  original. The app places it. The original's default place is 16 from the edges, above the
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
- **FilterChip:** the original's flat filter chip. `text` is its label and `checked` the
  original's `selected`; it is `checkable` from the start, so a tap toggles it and
  `toggled()` tells of it, where the original only calls `onSelected` and leaves the change
  to the app. A selected chip shows a check mark before its label and grows by its room
  (`showCheckmark`). `avatar` is an item before the label, an `Icon` for example, which gets
  the chip's size and color for icons; the check mark of a selected chip is then drawn over
  it. `tooltip` shows a tooltip over the chip. `enabled: false` is the original's chip
  without `onSelected`. Several chips stand in a `Wrap` or a row of the app's. A chip that
  is given a size keeps the container it wants, in its middle, as the original's does, and
  only one that is given less has a smaller one, with its label cut. A selected chip has a
  slight shadow while a pointer presses it, as the original's has. Not ported:
  `FilterChip.elevated`, and the properties for other colors, shapes and paddings of the
  label.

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
- `Divider`, `ListTile` and `LinearProgressIndicator` have no width of their own; give
  them one. A divider is one logical pixel thick, a `thickness` of 0 is a hairline of one
  screen pixel ([decision 0016](docs/decisions/0016-divider-thickness.md)).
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
- **Motion by springs with Material 3 Expressive:** under `Theme.styleVariant:
  Theme.Material3Expressive` a component moves by springs where Material 3 has a duration
  and a curve. The original has the springs (`Springs`) and no component that uses them, so
  which spring moves which part of a component comes from Material's library for Jetpack
  Compose, Compose Material 3 (Apache License 2.0, the version in `cmake/SourcePin.cmake`),
  the second origin of [decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md);
  the numbers of a spring are the original's, those of `Springs` for `Theme.motionScheme`.
  A spring has no duration: a spatial spring of the expressive scheme goes a little beyond
  its end and comes back, a change on the way bends the motion without a stop, and what is
  drawn rests on the end itself. The sizes, colors and places at the ends stay the
  original's, and so does every motion that Compose does not move by its motion scheme. So
  far `Switch` (and `SwitchListTile`), `FilterChip`, `NavigationBar`, the modal
  `BottomSheet`, `CheckBox` and `RadioButton` (and their list tiles), `TabBar`, `Menu` (and
  with it `PopupMenuButton`), `SnackBar`, `Tooltip`, `TextField` and `MultilineTextField`,
  the hint of `SearchBar`, `SegmentedButton` and the text colors of `ListTile` move so;
  each says below what its springs are. Where Compose's
  component is built otherwise than the original's (it scales a menu, a snack bar and a
  tooltip, where the original's menu grows from a corner, its snack bar rises and its
  tooltip only fades), the spring takes the original's number that does the same work, and
  what Compose moves that the original's component does not have is not ported; each entry
  says which. A number that the original's geometry cannot show beyond its end is kept in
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
  scroller of a tab bar that scrolls; some state in a `BottomSheet`; properties that stay
  empty or false in a `Menu` (four), a `SnackBar` (four), a `Tooltip` (three), a text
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
  Material 3: the opacity of a `NavigationDestination`'s indicator (1), the `bottomInset` of a
  `BottomSheet` (0), six of a check box's picture and a seventh that is new (the share of
  its side), the time and the opacity of a menu, the height and the opacity of a snack bar,
  the opacity of a tooltip, six of a text field's decoration with the switch of each of its
  six durations, and the hint's opacity of a search bar with the switch of its duration. A
  radio button's motion object is now a child of its picture.

  No difference between the levels, because Compose moves it without its motion scheme or
  not at all: the colors of a `Switch` (at once in Compose; the original's 300 ms stay), its
  press, hover and focus reactions and its drag; the check mark's own strokes and fade in a
  `FilterChip`, the fade of a disabled chip, the colors and the shadow of a chip (Compose's
  elevation is a tween of its own); the icon of a `NavigationDestination`, which changes at
  once, its ink and its tooltip, and everything of a destination whose label is always
  shown or always hidden but the indicator and the colors; the drag of a `BottomSheet`
  under the pointer and the rule by which a drag closes it; the shrinking of a check box by
  a pixel on its way, the radial reactions of a check box and a radio button and their
  colors, and a radio button's color at a hover; the ink, the hover and the divider of a
  `TabBar`, and the pages of a `TabBarView`, which Compose's tab row does not have and
  which keep their 300 ms; the label colors, the ink and the keyboard of a `MenuItem`; the
  time a `SnackBar` stays, its action and its close icon; the times after which a `Tooltip`
  comes and goes and its place; in a text field the hover over the fill, the shake of the
  label, the fade between the helper and the error text, the cursor and the selection.
  `StandardBottomSheet`, `DraggableScrollableSheet` and `SideSheet` have no springs yet: see
  [Known differences from the original](#known-differences-from-the-original).

  No difference because Compose Material 3 moves the whole component without its motion
  scheme: `Slider` (its thumb and its track follow the value at once, and its sources name
  no spring of the scheme), `Dialog`, `AlertDialog` and `SimpleDialog` (Compose's dialog is
  the platform's window, which Compose Material 3 gives no animation of its own), `Card`,
  `Divider`, `LinearProgressIndicator` and `CircularProgressIndicator` (durations of their
  own), `ScrollBar` and `ScrollIndicator` (times of their own), and the elevation of every
  component, which Compose moves in durations of its own. `MaterialBanner`, `ExpansionTile`
  and `Wrap` have no counterpart in Compose Material 3.

  Not ported, although Compose moves it by the motion scheme: the scale of a `Tooltip`, of a
  `SnackBar` and of a `Menu` as a scale (see their entries); the bending of a check mark
  into a dash; selected menu items, with their leading icon, their shape and their
  container color, and menu groups, which the original's menu does not have; of
  `SearchBar` everything but the hint, since Compose's springs there are those of
  its way into the search view and of its colors and its place under a list that scrolls,
  none of which the original's bar alone has; the container color of `AppBar` under a list
  that scrolls and the snap of a collapsing bar, which the style's `AppBar` and
  `BottomAppBar` do not have; the container shape and the elevation of Compose's list item,
  which it moves by the fast spatial spring where the item is pressed, selected or dragged
  (`ListItem.kt:1504-1505`): the original's `ListTile` has one shape and no elevation, so
  these would change its picture; and the springs of Compose's pull-to-refresh
  (`PullToRefresh.kt:598-601, 653-656, 791-797`), which move its own indicator's distance
  and its box, where the original's `RefreshIndicator` has another indicator with a motion
  of its own and nothing that corresponds.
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
- **Menu with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `Menu.kt`; so also the menu of a `PopupMenuButton`): the time by which the original's
  surface grows from its corner and its entries come is the fast spatial spring's, in the
  place of the 300 ms, and the opacity of the surface the fast effects spring's, in the
  place of the first third of that time. Compose scales its menu from 0.8; here the
  original's growth has that spring, kept within the menu's size, so nothing is seen beyond
  it. Closing begins at once, without the original's 100 ms. `opened()` comes when the
  springs rest, `closed()` when nothing of the menu is seen any more.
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
  two places and sizes, and the gap of an outline opens, by the fast spatial spring, a
  little beyond with the expressive scheme; the border's width goes between 1 and 2 by that
  spring; the colors of the label and of the border go from the color shown to that of the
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
- **SegmentedButton with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `SegmentedButton.kt`): when the check of a segment comes or goes, its label, or the icon
  in its place, goes from where it was to where the original lays it out now by the fast
  spatial spring, a little beyond with the expressive scheme; the check grows from nothing
  at its lower left corner by that spring while it fades in by the default effects spring,
  and is gone at once when it goes; a segment's own icon and the check fade into each other
  by the default effects spring. The original's segment changes at once. The shape and the
  sizes of the segments stay those of Material 3. A `SegmentedButton` without a `width` of
  its own still changes the width of its segments at once when a check comes, as the
  original does; the label then moves by what is left of its way inside the segment.
- **SearchBar with Material 3 Expressive** (origin of the springs: Compose Material 3,
  `internal/TextFieldImpl.kt`, the text field in its search bar): the hint of a bar without
  the focus that is emptied comes by the slow effects spring, in the place of the 20 ms; one
  with the focus has its hint back at once. Nothing else of the bar moves by a spring.
- `Slider` is the source's slider in its look of 2023, the source's default, with Qt's
  properties. A `stepSize` makes it discrete, with tick marks where they have room and with
  `label`, a text for the value, above the thumb while it is dragged. `secondaryTrackValue` is
  a second value, what is buffered of a song for example. `moved()` tells each value a user
  chooses, `changeEnded()` once the last one, also when a list took the touch in the middle of
  a drag. While a finger or a mouse is down the thumb stays with it, whatever value the app
  sets. A range should be a multiple of `stepSize`: else the last step ends before `to`. The
  label is the slider's name for assistive technology unless the app gives one, so a slider
  with a label needs an `Accessible.name` ("Volume"). Not ported: the look of
  `year2023: false`, vertical sliders, `RangeSlider`, `allowedInteraction`,
  `Slider.adaptive`, other shapes.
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
- **Card:** the original's elevated card, a surface in `surfaceContainerLow` with the radius
  12 and the elevation 1 around what is in it (`color`, `radius`, `elevation`). `margin`, 4 on
  every side, is the room around the surface and part of the card's size; one side is set with
  Qt's `topInset`, `leftInset`, `rightInset` or `bottomInset`. `padding` is the room inside, 0
  by default. The card is as high as its one child asks for, so several rows go into a
  `Column`. It clips nothing, takes no tap, and lets a press that its rows do not take go on to
  the list it is in. Only the elevated card is ported.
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
- **Wrap:** its children side by side, and in a further line where the width is used up, with
  `spacing` between two of a line and `runSpacing` between the lines, both 0. Qt's `Flow` has one
  spacing for both. Right to left with `LayoutMirroring`. A model that only moves rows of a
  `Repeater` in it calls `forceLayout()` afterwards. Not ported: the alignments, `direction`.
- A file that sets a property this style adds to one of Qt's controls imports
  `Material3`; with `import QtQuick.Controls` alone it runs, but qmllint reports the
  property as missing.
- The read-only properties whose names end in `Item` (`labelItem`, `iconItem`, ...) are
  the parts the image comparison measures.
- **TextField:** the style's `TextField` with the source's `InputDecoration` laid flat on it:
  `labelText`, `helperText`, `errorText`, `prefixIcon`, `suffixIcon` (icon names), `filled`,
  `border` (`TextField.Underline`, the default, or `TextField.Outline`), `fillColor`,
  `prefixText` (a text before the input that is no part of `text`, an "@" say; it shows with
  the focus or a text), `cursorWidth`, `cursorColor`, `scrollPadding` and `revealEnabled`
  (see [The on-screen keyboard](#the-on-screen-keyboard)). `placeholderText` is the source's hintText: a hint that does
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
  icons, `filled`, `border` with the values of `TextField`, ...) and `minLines` (1) and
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
- **SearchBar:** the original's search bar, the pill alone, without the search view: a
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

  With `Theme.Material3Expressive` its hint fades by a spring: see "SearchBar with Material 3
  Expressive" above.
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
  middle of the room above it and is not higher than that room. `AlertDialog` adds `icon`,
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
  half), decided with that velocity; the sheet of Material 3 keeps Qt's estimate. The scrim
  comes and goes by the default effects spring, and
  goes already while a drag holds the sheet below its half. `opened()` and `closed()` come
  when the spring rests, later than the 250 and 200 ms of Material 3, and the sheet takes no
  drag before it is open.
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
  ([decision 0031](docs/decisions/0031-parts-of-the-widgets-library.md)), and it draws nothing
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
  a menu opens and closes by springs: see "Menu with Material 3 Expressive" above.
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
  0020](docs/decisions/0020-gallery-scrolling-as-a-build-setting.md)) binds what its scrollers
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
  by default), `BackButton` ("Back"), `CloseButton` ("Close"), `ButtonSegment`, `FilterChip` and
  `NavigationDestination` (its label by default, 42 above it) have a `tooltip` property that
  shows one. With
  `Theme.Material3Expressive` it fades by a spring: see "Tooltip with Material 3 Expressive"
  above.
- Popups (dialogs, menus, snack bars, tooltips) take the theme of the item they are
  declared in, see [Theme](#theme).
- Accessibility comes from Qt's templates: a button has the role of a button and its
  `text` as its name (an `IconButton` draws no text: its `text`, or else its `tooltip`,
  is the name, and a tooltip beside a text is the description), a
  checkable `IconButton` is a button that is selected while checked, a segment of a
  `SegmentedButton` a button that is selected while its segment is (and, except on iOS,
  checked, since Qt tells the other platforms only that), named by its label or, without
  one, its `tooltip`, a `FilterChip` a button that is selected while it is `checked`, told
  in the same way, with its `tooltip` as description, or as name while it has no text (the
  delete button of a chip that can be deleted is a button of its own inside it, named by
  `deleteButtonTooltipMessage`, or "Delete" where that is empty), a
  `TabButton` and a
  `NavigationDestination` the role of a tab that is selected in the same way and can be
  pressed, with "Tab 1 of 3" as the description, a `RadioButton` and a `RadioListTile`
  the role of a radio button that is checked or not, also where the app's model chooses, the
  header of an `ExpansionTile` a button whose description says "Expanded" or "Collapsed", any
  other tile has the role
  of a list item with its title as name (an `ItemDelegate` its `text`, selected while
  `highlighted`), a progress indicator the role of a progress bar
  with its value (an indeterminate one has none), a divider the role of a separator.
  Apps can set `Accessible.name` and `Accessible.description` on these.
  Dialogs are the exception: a dialog's name is its `title` and cannot be replaced, and
  its content is read as a text of its own after the title (see
  [Known differences](#known-differences-from-the-original)).

### Material 3 Expressive coverage

Every part of the module that is a component has one answer here for its second level
([decision 0032](docs/decisions/0032-material-3-expressive-as-a-second-level.md)): `ported`
(it has an Expressive form or motion; the origin is the original, `material_ui`, or Compose
Material 3), `no difference` (the origins draw and move it the same in both levels) or
`open` (an origin has an Expressive side, or the part has none to take it from, and nothing
of it is ported). A part is its directory below `src/material3`. What a row says in a few
words is told in full under [Components](#components), in the entry of the component and in
"Motion by springs with Material 3 Expressive", and under
[Known differences from the original](#known-differences-from-the-original). The CTest entry
`expressive/coverage` fails when a part has no row here and is not named below as no
component (`tools/expressive_coverage/check_coverage.py`).

| Part | Status | Origin, or why | Still open in it |
|---|---|---|---|
| `appbar` | open | Compose Material 3 moves the container color of its bar under a list that scrolls, and the snap of a collapsing bar, by its motion scheme; the style's `AppBar` has neither. `BackButton` and `CloseButton` follow the theme as the `IconButton`s they are | |
| `bottomappbar` | open | As `appbar`: what Compose moves of a bar under a list that scrolls, the style's `BottomAppBar` does not have | |
| `bottomsheet` | ported | Compose Material 3: the modal `BottomSheet` rises, sinks and settles by springs, with its scrim | `StandardBottomSheet`: Compose's sheet of a scaffold shows, hides and settles by springs, which would replace the physics of the framework's widget that moves it. Compose's partially expanded sheet and its predictive back |
| `buttons` | ported | `material_ui`: `TextButton`, `FilledButton` (also `tonal`), `OutlinedButton`, `IconButton` in its four kinds and the extended `FloatingActionButton` | The regular, the small and the large `FloatingActionButton` and `ElevatedButton`, which the original has with Expressive defaults: the style has none of them in either level |
| `card` | no difference | Compose moves nothing of it by its motion scheme | |
| `checkbox` | ported | Compose Material 3: the mark and the colors by springs | The bending of the check into the dash |
| `chip` | ported | Compose Material 3: the two rooms of a `FilterChip` and what is in them by springs | The shapes of the second form of Compose's filter chip, which change when it is pressed or selected: its springs are marked there as to be replaced |
| `controls` | no difference | A window, a page and a text have no form and no motion of their own in either origin | |
| `dialog` | no difference | Compose's dialog is the platform's window, without an animation of Compose Material 3. Its buttons follow the theme | |
| `divider` | no difference | Nothing of it moves | |
| `draggablescrollablesheet` | open | The framework's widget with its own physics; Compose's sheet of a scaffold settles by springs, which would replace those | |
| `expansiontile` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original | |
| `itemdelegate` | ported | Compose Material 3: the color of its text by a spring, as a `ListTile`'s | As `listtile` |
| `listtile` | ported | Compose Material 3: the colors of the title and the subtitle by a spring | The container shape and the elevation of Compose's list item where it is pressed, selected or dragged: the original's tile has one shape and no elevation |
| `materialbanner` | no difference | No counterpart in Compose Material 3, and no Expressive form in the original | |
| `menu` | ported | Compose Material 3: a `Menu` opens and closes by springs | The scale of the menu as a scale; selected items with their icon, shape and container color, and menu groups, which the original's menu does not have |
| `navigationbar` | ported | Compose Material 3: the indicator and the colors of a destination by springs | Compose's `ShortNavigationBar`, the bar it marks as the Expressive one, another component with other sizes and places |
| `progress` | no difference | Durations of their own in Compose. The wavy indicators and the loading indicator are components of their own, below | |
| `radio` | ported | Compose Material 3: the dot and the colors by springs | |
| `refreshindicator` | open | Compose's pull-to-refresh moves its indicator's distance and its box by springs; the original's `RefreshIndicator` is another indicator with a motion of its own and nothing that corresponds | |
| `scrollbar` | no difference | Times of its own; Compose Material 3 has no scroll bar | |
| `searchbar` | ported | Compose Material 3: the hint by a spring | The way into the search view, the colors and the place under a list that scrolls: the style's `SearchBar` is the bar without its search view |
| `segmentedbutton` | ported | Compose Material 3: the label, the icon and the check of a segment by springs | |
| `sidesheet` | open | From Material's Android library (decision 0025); neither the original nor Compose Material 3 has a side sheet, so its springs have no origin yet, and it moves as with Material 3 | |
| `slider` | no difference | Compose moves it without its motion scheme: the thumb and the track follow the value at once | |
| `snackbar` | ported | Compose Material 3: the rise and the opacity of a `SnackBar` by springs | The scale of the bar as a scale |
| `swipeablelistitem` | no difference | Its origin, Material's Android library, has no Expressive form of it. The `IconButton`s of a `ListItemRevealLayout` take the shapes and the colors of the level | |
| `switch` | ported | Compose Material 3: the thumb's place and size by a spring | |
| `tabs` | ported | Compose Material 3: the indicator, the colors and the scrolling of a `TabBar` by springs. The pages of a `TabBarView` keep their time: Compose's tab row has none | |
| `textfield` | ported | Compose Material 3: the label, the border, the hint and the prefix of `TextField` and `MultilineTextField` by springs | |
| `tooltip` | ported | Compose Material 3: the opacity by a spring | The scale of the tooltip |
| `wrap` | no difference | A layout; no counterpart in Compose Material 3 | |

The other parts are what the components are made of and what they read (the theme, the
tokens, the springs, the gestures, the ink, the shadow, the icons) and have no level of
their own; the motion of a check box and a radio button, which the two share, is answered
for by their rows. The check reads their names from the next paragraph, and nothing else
stands in it.

Not components: `accessibility`, `color`, `density`, `elevation`, `gesture`, `icons`, `ink`,
`motion`, `outline`, `reveal`, `shadow`, `shape`, `spring`, `state`, `theme`, `toggle`,
`typography`, `viewinsets`, `warmup`.

Open without a part, because the style does not have the component at all: the loading
indicator and the Expressive type scale, which the original has (`loading_indicator.dart`,
`generated/typography_defaults_m3e.g.dart`), and from Compose Material 3 the button group,
the split button, the toggle button as a component of its own, the menu of a floating action
button, the toolbars, the wavy progress indicators and the new shapes and sizes of that
level. Each enters as decision 0032 says: from the original where it has it, else from
Compose Material 3.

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
([decision 0025](docs/decisions/0025-parts-the-source-lacks.md)). It is tested against the
numbers of its origin, which its files name with file and line; it has no picture of an
original to be compared with, so a wrong reading of the origin shows only in those tests and
in use. Its page in the gallery has no counterpart in the counter gallery, which lists it
as not in the original.

| Component | Origin |
|---|---|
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

## Known differences from the original

Each is stated where the code is, with its sources; the file is named here.

- **Letter spacing and glyph advances** are kept in 64ths of a pixel by Qt, and the rest
  is cut off: 0.4 becomes 25/64, 0.15 becomes 9/64, 0.1 becomes 6/64, and each glyph's
  advance loses up to 1/64. At 12 px a text is up to 0.33 % narrower ('Supporting text' in
  bodySmall: 87.406 against 87.697). What is sized by its label follows: a button with the
  label "Label" is 0.087 narrower, which moves the rounded ends of an outlined button's
  outline by a fraction of a pixel, and the outline's gap in an outlined `TextField` ends
  up to 0.06 device pixels earlier than in the original
  (`src/material3/typography/textstyle.h`).
- **Kerning in the system font of iOS and macOS** is that of its large shapes for all sizes
  in Qt; "Supporting text" is up to 0.3 % wider for it (`src/material3/typography/textstyle.h`).
- **Glyph positions:** the original's text engine puts half of the letter spacing before
  each glyph, Qt does not. Glyphs, and a text field's selection, start 0.25 further left
  for bodyLarge (`src/material3/textfield/TextField.qml`).
- **The place of the glyphs in a line** is computed from the line height in whole pixels,
  where the source computes it from the product before rounding: the baseline differs by
  at most 0.1 pixels in the fifteen styles (`textstyle.h`).
- **The text scale has a floor and a ceiling:** at `Theme.textScale` 0, and wherever a style's
  scaled size is below one pixel, the original draws nothing; Qt has no font below one pixel, so
  the style's font has one pixel and its line the multiple of that pixel, the two always fitting
  together. A scaled size above 65535 pixels, the most `QFont` takes, is drawn at 65535.
  `Theme.textScale` refuses a scale above 100 with a warning and keeps its value, as it does a
  negative one; the original has no maximum (`src/material3/typography/textstyle.h`,
  `src/material3/theme/theme.h`, decision 0026).
- **Native tracking:** with `Theme.nativeTracking` the system font of iOS and macOS is spaced
  as native apps space it, not as the original spaces it: 0.8 pixels narrower per glyph at 16
  pixels. Its known limit is the pinned optical size: the shapes stay the original's, those
  for 17 points on macOS and for 29 on iOS's seven large styles, where native text takes the
  shapes of its size. displayLarge on macOS is 421.55 pixels wide where native text is
  370.61. Without the input the original's spacing is drawn
  (`src/material3/typography/textstyle.h`, decision 0029).
- **Native line height:** with `Theme.nativeLineHeight` the lines of the system font of iOS
  and macOS are the font's own, not the multiples of Material 3: bodyLarge 19 pixels on macOS
  where the original has 24. They are rounded to whole pixels, as every line, where native text
  keeps the fraction (bodyMedium 16 where native text has 16.48). The controls whose height
  comes from their lines get lower with them: a text field on iOS 51 pixels instead of 56, a
  snack bar of one line 44 instead of 48, an alert dialog 8 lower; at large text scales also a
  button whose label is higher than its least height. The line is the system font's also
  for glyphs from another font, where native text takes the tallest font's line: Thai with
  stacked marks and emoji touch the next line (native Thai lines are 22 pixels at 16). Without
  the input the original's lines are drawn (`src/material3/typography/textstyle.h`,
  decision 0030).
- **A density of an unknown name:** `Theme.visualDensity: "tight"` is refused with a warning and
  the density stays, set or the platform's; the original has no names to get wrong, its named
  densities are constants (`src/material3/density/visualdensity.h`, decision 0027).
- **The ellipsis of a single line that is cut off** stands at the end of its letters, where the
  original puts it at the end of the layout: in a mirrored layout a Latin label or helper text of
  a text field ends in "..." at the right, the original's at the left, and a Hebrew one that is not
  mirrored the other way round. The original lays out the whole paragraph in the direction around
  it; Qt takes the paragraph's direction from its first letter, and a `Text` has no property for
  it (`src/material3/textfield/TextFieldDecoration.qml`).
- **A tab's text that does not fit** ends in an ellipsis; the original fades it out
  (`src/material3/tabs/TabButton.qml`).
- **The highlight of Latin lines in a mirrored `MultilineTextField`:** the lines between the first
  and the last one are highlighted from where the longest line begins, in the original each from
  its own begin (`src/material3/textfield/MultilineTextField.qml`).
- **The highlight at the end of a wrapped line** of a `MultilineTextField` reaches about 5 pixels
  further in the original, in a layout that is not mirrored; seen, and the cause not looked for.
- **`baselineOffset`** of a text that is aligned to the center or the bottom of its own
  item is Qt Quick's and leaves out what such a text is moved by (measured for
  `bodyMedium` in the system font of macOS: 1.5 and 3 pixels too high). The text is drawn
  where the source draws it; top-aligned text reports the baseline it has (`textstyle.h`).
- **Glyphs the font lacks** come from another font. The source lets such a run of text
  make its line higher; here the place of the glyphs is that of the font asked for
  (`textstyle.h`).
- **Only the text geometry for scripts like the Latin one** (the source's `englishLike`)
  is ported; its `dense` and `tall` sets are not, every language gets the same sizes
  (`src/material3/typography/typography.h`).
- **The ripple is the same on every platform**, the source's `InkRipple`, also on
  Android, where the source's default is `InkSparkle`
  (`src/material3/ink/StateLayer.qml`, `inkripple.h`).
- **At most four ripples** are drawn together, the newest four; the source keeps every
  ripple until it has faded (`src/material3/ink/inkfeatures.h`).
- **A disabled `StateLayer` is empty at once**, where the source lets a running ripple
  fade. Shapes other than rounded rectangles are not supported (`StateLayer.qml`).
- **The shadow** is the one of the renderer the reference images are made with: Skia's
  shadow for a directional light, an ambient and a spot layer. The source's other
  renderer, Impeller, which draws on devices, uses another model and differs slightly
  ([decision 0008](docs/decisions/0008-shadow-model.md),
  `src/material3/shadow/physicalshadow.h`).
- **`Icon`'s default color is not a role of the color scheme**: black at 87 % on a light
  theme (`#dd000000`) and white on a dark one, as the source sets it in Material 3 too
  (`theme_data.dart:622-624`, `constants.dart:63` and `:69`, cited in
  `src/material3/icons/Icon.qml`). A control sets the color its defaults name.
- **Accessibility of a dialog**: Qt makes an open dialog one element with the role of a
  dialog and its `title` as name, and `Accessible.name` or `Accessible.description` set on
  the dialog have no effect there. The content is a text element of its own, read after
  the title and before the buttons, not the dialog's description as in the source.
- **A checkable `IconButton`** is a button that is selected while it is checked, as in the
  source. Qt also reports it as checkable, so iOS reads its state as checked or unchecked
  besides the trait "selected", and macOS gives the button the value 1 or 0. That is the
  same in both levels. A click selects it, as every checkable button of Qt; the source's
  is selected by its app only.
- **The ripple of an `IconButton` that is a toggle button** follows the button's color
  while it runs with `Theme.Material3`; the source's keeps the color of the moment of the
  press in both levels (`ink_well.dart:1132-1135`). With `Theme.Material3Expressive` it keeps
  it here too, as the ripple of every button in its Expressive form does, the label buttons
  included.
- **An `IconButton` of Material 3 Expressive that is given exactly the width or the height of
  its tap target**, 48 for the default size, counts as not given a size in that direction,
  and draws its container of 40 in the middle, where the source's button that is given 48
  has a container of 48. The size is seen by its difference from the implicit one
  (`ButtonGeometry.qml`); with Material 3 that could happen only where the theme pads tap
  targets, with Expressive it happens on the desktop too. Any other size is the container's.
- **A change of `Theme.styleVariant` while a button is pressed** can end the ripple that
  runs: an outlined `IconButton` and a `FloatingActionButton` show their press in a state
  layer of its own with Material 3 and in the one of hover and focus with Expressive, and
  the press moves from one to the other.
- **The outline's color and the elevation at a change of the level** go to their new
  values over 200 ms, as in the source, while the shape, the sizes and the fill are those
  of the new level at once.
- **The outline of an outlined `IconButton` of Material 3 Expressive** that is selected or
  deselected comes and goes by its color, at its full width, as that of an `OutlinedButton`
  does.
- **The width of an `IconButton` and its size and shape** are properties of the button
  (`iconButtonWidth`, `sizeVariant`, `shapeVariant`), not of an `IconButtonTheme` around it,
  so a component that holds icon buttons has them in the default size: the source's
  theme could give them another one.
- **A `FloatingActionButton` of Material 3 Expressive** has no `sizeVariant` or
  `shapeVariant`, as in the source, and none of the regular, small and large forms, which
  the source has in that level as well (`generated/fab_defaults_m3e.g.dart:89-127`).
- **A checkable `FilledButton` or `OutlinedButton`** is selected by a click, as every
  checkable button of Qt; the source's toggle button is selected by its app only. With
  `Theme.Material3Expressive` iOS is told that it is selected, the other platforms that it
  is checked. With `Theme.Material3`, and a checkable `TextButton` in both levels, it is what
  Qt Quick Controls makes of it, a check box for assistive technology when it is made
  checkable: the source's Material 3 buttons have no toggle form to see, and its
  `TextButton` cannot be a toggle button.
- **The pressed shape and the keyboard:** the source holds the pressed state of a button for
  100 ms when Space, Return or Enter activate it, so its Expressive button goes towards the
  pressed shape for 100 ms and back. Here Return and Enter click without a pressed state,
  and Space shows the pressed shape for as long as the key is held.
- **Another level while a button is there:** a change of `Theme.styleVariant` shows the shape
  of the new level at once, where the source's `Material` goes there over 200 ms. So a
  button that is made without a parent and given one later, which comes to its theme only
  then, does not move into its shape.
- **The first picture of a shape on its way** shows what the time since the press made of
  it, up to one picture's time, as every animation of Qt Quick that begins between two
  pictures; the source's shows the shape the way began with.
- **The shape of an Expressive button on its way:** the source moves the shape, the
  elevation and the outline of a button in one animation, which begins anew when any of the
  three changes; here each has its own, of the same duration and curve. With the defaults
  they differ only when an `OutlinedButton` that is a toggle button is selected or
  deselected while it is pressed and its shape is still on its way: the source begins the
  way of the shape anew, here it goes on. The outline of such a button comes and goes by
  its color, at its full width, where the source also lets the width grow and shrink.
- **The level of a button is `Theme.styleVariant`**, one inherited value for every kind of
  button, where the source has a variant on each kind's component theme; the size and the
  shape are properties of a button, not of a theme around it.
- **A fill the app gives a `TextButton` or an `OutlinedButton`** also holds while the button
  is disabled, as in the source. That the app gave one is seen by its difference from the
  default, so with Material 3 Expressive an app that assigns the default's own color has
  the disabled fill of the defaults.
- **CheckBox:** a mouse's hover shows on every platform. On ios and android the source
  shows it only after a key was pressed (or with a mouse connected from the start): its
  focus highlight mode, which the style does not have (`src/material3/checkbox/CheckBox.qml`).
- **What iOS is told:** Qt tells the value of a `CheckBox` and a `Switch`, 1 or 0, as the original
  does, and not that they are switches. A list tile is named there by its title and its subtitle,
  as the original's; an app that sets `Accessible.name` itself puts in what belongs to it, for a
  description is only a hint on iOS. On the other platforms the subtitle is the description.
- **The texts of a list tile** fade when the tile is selected or enabled, or no longer. The
  original fades them for every change of their color; here a change of the theme, the color
  scheme, `textColor` or `selectedColor` is shown at once and ends a fade that is on its way
  (possible later). A tile whose `title` or `subtitle` changes in the same step does not fade,
  because in a list that is another row; the original's fades. A row of a `ListView` with
  `reuseItems` that comes back with the same title and becomes the current one in the same step
  may fade once (`src/material3/listtile/listtiletexts.h`).
- **Card:** a press on the bare surface reaches also an item that lies behind the card without
  being around it; the original keeps it from that one. Another elevation is shown at once
  (`src/material3/card/Card.qml`).
- **ExpansionTile:** `enabled: false` disables the content too, as Qt Quick's `enabled` does; the
  original's disables the header only. Whether the tile is open is told as text in the
  description, since Qt Quick's `Accessible` has no expanded state, and Android hears no text
  for what a tap does. When the content goes with the focus in it, the header gets the focus;
  in the original what had it before (`src/material3/expansiontile/ExpansionTile.qml`).
- **RadioButton:** what is said of `CheckBox` about the hover. In a group whose chosen button
  is disabled the Tab key stops at the first one that is not; the original seems to leave such
  a group out (read, not tried). Qt gives a tap on the chosen button a `clicked()`, where the
  original says nothing. A screen reader hears a radio button and whether it is checked, not
  its place in the group (`src/material3/radio/RadioButton.qml`, `radiochoice.h`).
- **TextField:** the counter of `maximumLength` and `suffixText` are not ported, nor is the
  floating cursor of the keyboard of iOS (a long press on the space bar), which
  Qt 6.11.3 does not report (its text input for iOS has none of UIKit's methods of a floating
  cursor, `qiostextresponder.mm`); UIKit moves the cursor then through Qt as with any selection. The handles, the toolbar and the menu of `Theme.StyleControls`
  (also in `MultilineTextField` and `SelectableText`): words end where Qt's do, at punctuation
  too, where the original keeps "don't" one word; a change of the text or the selection that an
  app makes takes them away, the original keeps them; a
  drag of a handle begins after 18 pixels along one axis from the drawn handle, 36 beside it and
  2 from iOS's collapsed one, the original's after as many in any direction. Share is offered
  only with `Theme.selectionShare`, and the app shares. The magnifier shows the picture of the
  window's top item, or of the open popup, that holds the field, on the window's color: what lies
  outside of it is not in the lens, and in a popup the handles are in its picture and under it,
  where the original has them above and outside; the picture is scaled with a linear filter,
  and the shadow's blur is taken across its outline only. Look Up, Search Web and Live Text, which
  the original offers on iOS, and the buttons of the platform's text processing are not
  ported, but for Look Up in the system's menu of a tool (`Theme.selectionMenu`), which the
  system does; the original's Cupertino toolbar offers Look Up too. A drag of a handle and a
  long press bring the end they move into view as the original does, in the field and in the
  Flickables around it, at once and without `scrollPadding`, as far as the finger has gone; on
  iOS the text scrolls instead while the finger is held beyond what shows, as the native one
  does (decision 0024). Paste is offered when the clipboard has a text, asked at the original's moments:
  after Copy and Cut, when the toolbar shows, when the app is active again, and when Qt tells
  of a change. On iOS UIKit's pasteboard answers (`hasStrings`, as in the original), in the
  style's only code that talks to iOS directly (`src/material3/textfield/clipboardstatus.cpp`,
  through the Objective-C runtime): it never brings up iOS's question whether the app may
  paste, which reading the text does, and it works in an app that blocks the clipboard's
  signals, as the gallery does for QTBUG-149610. Elsewhere the field's own rule for Qt's
  `canPaste` answers, asked again at those moments, but of the clipboard's formats only, never
  of its content, which macOS asks the user about: Paste is offered for a text format whose text
  is empty, where Qt's `TextInput` does not offer it (the original asks `hasStrings`, a question
  for the format too). On Android the clip's description answers whether it has a text type, as
  in the original's engine, through Qt's JNI classes: the clip, which Android 12 and later tell
  the user of, is never read, nor is Qt's clipboard asked, which reads it. With
  `Theme.PlatformControls` nothing is asked. The toolbar stands at a secondary click
  only when that opened it; the original keeps the place of the last one for every later
  toolbar of the field. On iOS (decision 0024) the parts are the Cupertino ones; the system's edit menu and loupe
  come from a tool (`Theme.selectionMenu`, `Theme.selectionLoupe`), and the ported Cupertino
  toolbar and magnifier are the fallback without one: the magnifier shows the window's items
  but itself, each taken of the part under the lens, and its elliptical corners and its outer
  shadow are drawn by a shader that is close and not exact. The toolbar's labels are in the
  theme's font family; the original's
  name none and are in the system's font (`src/material3/textfield/TextSelectionHandles.qml`). The `prefixText` is an element of its own
  for assistive technology in the original, read before the field; here it is the first line of
  the field's name, while it shows as there. A focus an app gives with `forceActiveFocus`
  selects nothing; only the tab key selects all, on desktop platforms (`TextField.qml`).
- **MultilineTextField:** the text of a field that is higher than its lines begins at the top;
  the original puts a short one into the middle of an outlined field, unless
  `textAlignVertical` is `TextAlignVertical.top`. No `maxLength`, `textAlign` and `prefixText`.
  After a press of the mouse that was held for long without moving, a drag selects nothing, here
  and in `TextField` (Qt 6.11.3: `qquickpresshandler.cpp:65-82`). Page Up and Page Down go by
  the place of the cursor each time; the original remembers the one the first of them began at.
  `editor.contentWidth` is the width the text is wrapped at
  (`src/material3/textfield/MultilineTextField.qml`, `linelayout.h`).
- **SelectableText:** the highlight is as high as the letters and has gaps between the lines. The
  arrow keys with Shift select only with `selectByKeyboard: true`. A press beside it on something
  that takes no focus leaves the selection.
- **SearchBar:** a press beside the text, on a leading `Icon` or in the padding, places the
  cursor at the nearest end of the text, where the original's tap only gives the focus. While
  it is disabled the surface and its shadow fade as one picture and the text and the slots
  each over it, where the original fades the whole bar as one; a letter is mixed with the
  faded surface by about a quarter of the difference to what lies behind. A finger's press on
  the text gives the focus at its release, as in the style's `TextField`; on macOS the original
  gives it at once and shows the cursor while the finger is down. It keeps no width
  between `constraints.minWidth` and `maxWidth` of its own, and asks for `minWidth` where
  `maxWidth` is `Infinity`; an item in a slot higher than `maxHeight` keeps its height. A
  minimum above its maximum is taken as the original's release build takes it (its debug build
  asserts): the bar is `minHeight` high where its content is lower and `maxHeight` high
  otherwise, and asks for `minWidth`. The bar's own `activeFocusOnTab` is false: the text's
  stop of the Tab key is an item between the slots; set to true, it gives back Qt's own chain,
  the bar before its slots, and it cannot take the enabled bar out of the chain. At the end of
  the chain Tab in the text goes on to the window's first stop also in a window inside another
  one, where Qt's own step hands the focus to the parent window, for which Qt has no public
  way. No search view, suggestions, `SearchBarTheme`, shape, side or padding as properties
  (`src/material3/searchbar/SearchBar.qml`).
- **Switch:** an app that handles `onPressAndHold` gets no toggle from a press that was held
  that long, also when the thumb is dragged afterwards: the thumb goes back (Qt 6.11.3:
  `qquickabstractbutton.cpp:189`). A mouse's hover and the keyboard focus show the circle on
  every platform.
- **Slider:** a finger's press changes the value after 100 ms, at the release of a tap or when
  it went 18 pixels sideways, wherever the slider is. In the source it waits only where
  something else wants the finger, as in a list, and jumps at the press elsewhere; a mouse
  does that here too, and a stylus, which the source treats as a finger. A scroller of the app
  that holds a press back before it hands it on delays the slider by that time too, and one
  that takes a touch by itself has to respect `QQuickItem::keepTouchGrab()`. A value the app sets
  during a drag does not move the thumb; the source shows it until the next move. Assistive
  technology hears the value as a number, not as a percentage or as the label: Qt has no text
  for it (`src/material3/slider/Slider.qml`, `sliderinput.h`).
- **TabBar:** a text that does not fit its tab ends in an ellipsis; the original fades it out.
  The arrow keys move the focus from tab to tab and stop at the last one. The place of a tab,
  "Tab 1 of 3", is its description for assistive technology, where the original adds it to the
  name. `position: TabBar.Footer` leaves the indicator at the bottom, and a disabled tab looks
  like the others; the original has neither. In a bar that scrolls, the chosen tab rests 52
  beyond the middle, as in the original (`src/material3/tabs/TabBar.qml`).
- **TabBarView:** a tap on a page that is on its way is heard by what lies there. A finger that takes
  the pages on the way to a tab that is not beside takes the indicator along at once. In a plain
  `Flickable` the pages come to rest on a curve and not with a spring
  (`src/material3/tabs/TabBarView.qml`).
- **RefreshIndicator:** over a plain `Flickable` the pull is the way of the content, half of the
  finger's, also on Android. Without `noSpinner`, `adaptive` and `triggerMode`
  (`src/material3/refreshindicator/RefreshIndicator.qml`).
- **ScrollIndicator:** the original shortens its bar by all of the window's insets, also where the
  list does not reach under them; here it is by the part that lies over the bar
  (`src/material3/scrollbar/ScrollIndicator.qml`).
- **ScrollBar:** on iOS the phone gives no tick when the thumb is taken, for which Qt has no public
  way; a drag of the thumb stops at the ends of the list and does not fling it, where the original
  goes past the end and on. `interactive: false` holds on iOS too. A program that writes
  `contentY` during a drag is overruled by the next move; in the original a jump ends the drag.
  A finger beside the bar takes the thumb only near it; the original pages after 100 ms where one
  is held beside the track, on the desktop (`src/material3/scrollbar/ScrollBar.qml`,
  `scrollbarinput.h`).
- **A press outside a text field** takes the focus from it, as in the original: with a mouse or
  a stylus, and on a desktop with a finger too. The original's `TextFieldTapRegion`, for buttons
  that belong to a field, is not ported: set the field's `releaseFocusOnPressOutside` to false.
  The focus goes to the focus scope around the field: a dialog or a bottom sheet closes with
  Escape as before, and a `Page` or a `FocusScope` goes on hearing keys with `Keys`. An `Item`
  that does so around a field hears none after such a press. A control of the style does not
  take the focus itself. An app that wants that sets `focusPolicy: Qt.StrongFocus`.
- **A word that is still being composed** (Japanese or Chinese, most words on Android) is in
  the original's text already; Qt keeps it apart in `preeditText`. So that `clicked()` and
  `toggled()` find the whole `text`, a control of the style ends the composing when it is
  released: the word stays as it is, and its suggestions go. On the controls that toggle, a
  scroll that begins there ends it too. A `MouseArea`, a `TapHandler` or a `Shortcut` of the
  app that reads a field's text calls `InputMethod.commit()` first.
- **Keeping the line in view:** moving only the cursor or the selection scrolls nothing; the
  original's field follows the user there (flutter: `widgets/editable_text.dart:5147`), and
  Qt does not tell the user's move from the program's. A read-only field scrolls nothing;
  the original's does while the keyboard comes up. No more room for the handle of a selection
  on Android. A drag goes on when the user types meanwhile. In a `Flickable` that gets lower
  while the keyboard is up the line is brought into view once more
  (`src/material3/reveal/caretreveal.h`).
- **AppBar:** in a toolbar lower than 48 an `IconButton` keeps its height of 48 with
  `Theme.Padded` and is cut to the bar, where the original's constraints make it as high as
  the bar; what is drawn and takes taps is the same part of it. A negative `toolbarHeight` is
  0 (`src/material3/appbar/AppBar.qml`).
- **Dialog:** a fade that is turned around begins anew. While it fades,
  what its content draws outside of the surface is not seen.
  Above the keyboard and in the middle of the safe area it is drawn moved, and its `x`
  and `y` stay those of the middle of the window. An app's own footer, such as a `RowLayout`, gets no padding from
  the style.
- **SimpleDialog:** the arrow keys do nothing until a row has the focus (Tab). No scroll bar of
  its own on the desktop.
- **Menu:** `popup()` with an item moves the menu so the item lies at the point (Qt);
  `PopupMenuButton` never passes one. An entry with `visible: false` can still become
  current by the arrow keys: give it `enabled: false` as well. Arrow keys do not wrap.
  `menu.currentIndex` is not updated when entries are inserted in front of the current
  one. No expanded state for the button. An entry's `background` and `contentItem` are null
  until its menu opens for the first time, as a tab's `background` is until its first hover,
  focus or press: to have none, assign an empty `Item`, not null.
- **SnackBar:** it sits in the window's overlay, above other
  popups; the overflow rule uses the parent's width; no navigation bar or
  floating-button handling; its buttons are not in the window's Tab order (once focused,
  Tab and Backtab lead back out); no swipe to dismiss; the floating margin always takes
  presses.
- **SnackBarMessenger:** it shows its bar in one item, where the original shows one in every
  `Scaffold` below it, and its time runs on while another page or a dialog covers it.
  `clearSnackBars()` tells of the messages it drops, with the reason `Remove`; the original never
  does. No `snackBarAnimationStyle` and no material banners
  (`src/material3/snackbar/SnackBarMessenger.qml`).
- **MaterialBanner:** only the form that a page has in it. The one the `ScaffoldMessenger` shows,
  with its motion and its announcement, is not ported, nor are the paddings and
  `forceActionsBelow` (`src/material3/materialbanner/MaterialBanner.qml`).
- **SegmentedButton:** a label higher than the room between a segment's paddings stays centred
  and is cut only at the stadium inside the outline; the original's text shrinks to that room,
  starts at its top and is cut at its bottom (`button_style_button.dart:563-568`; flutter:
  `rendering/paragraph.dart:972, 985-987, 1056`). The cut at the stadium runs through an offscreen
  layer, and only while a label or an icon reaches out of the stadium; the original clips every
  segment always (`segmented_button.dart:1087-1108`;
  `src/material3/segmentedbutton/SegmentedButton.qml`).
- **FilterChip:** a label that does not fit ends in an ellipsis, where the original fades it
  out (`chip.dart:1427`). An avatar that is given or taken away while the chip is shown
  appears and goes at once, where the original fades it over 150 ms (`chip.dart:1434-1438`);
  its room opens and closes as in the original. The scrim under the check mark of a disabled
  chip with an avatar covers the avatar's whole circle, where the original's covers only what
  the avatar painted (`chip.dart:2156-2158, 2198-2204`). A chip that is wider than its
  container, one narrower than the padded tap target or one that was given more width,
  takes a press beside the container too, the original only above and below
  (`chip.dart:1550-1571`). A tap toggles the chip itself; set `checkable: false` to decide
  in `clicked()` as the original's `onSelected` does. The splash of a chip with a `tooltip`
  begins with the press of a finger, where the original's begins 100 ms later or with the
  lift, since its tap competes with the tooltip's long press (as `NavigationDestination`
  has it). No elevated chip
  (`src/material3/chip/FilterChip.qml`, `src/material3/chip/ChipContent.qml`).
  The delete button: for assistive technology it is as large as the strip that takes its
  taps, the last 28 inside the chip's padding with the padding after them, as high as the
  chip, where the original gives it a square of 48, or 40 with shrunk tap targets, changed
  by the density, around the icon (`chip.dart:1276-1285, 2455-2462`), and its tooltip is
  around that strip, where the original's is around the icon. `deleteIcon` is an icon's
  name and no widget, and there is no `deleteIconColor`. A delete button that is taken away
  is gone at once and takes no tap while its icon fades out. An icon that comes back while
  it fades out goes on from where it is, where the original begins a new one beside the old.
  With a mouse on the delete button of a chip that has a `tooltip`, both tooltips are
  hovered, where the original shows the delete button's alone. On iOS, Qt's bridge lists
  the children of an element before the element, so VoiceOver may read the "Delete" of a
  chip before the chip; not yet checked on a device. The radius of its splash is
  14.4, also where the app gave the chip other paddings, which the original adds
  (`chip.dart:1293`; `src/material3/chip/ChipDeleteButton.qml`,
  `src/material3/chip/ChipDeleteInk.qml`).
- **FloatingActionButton:** the extended form only; no regular, small or large button, no
  `isExtended` false, hero, shape, or colors and elevations of the states as properties, and
  nothing of the `Scaffold`'s places, their animation and the way the button appears
  (`FloatingActionButton.qml`).
- **BottomAppBar:** no notch, floating action button, elevation, shadow, tint or clip. It
  takes every press that its items do not. Behind the on-screen keyboard it keeps the
  lower inset, which the source's bar loses there (`BottomAppBar.qml`).
- **NavigationBar:** destinations are icons by name and a text, not any widget; no
  `animationDuration`, elevation, shadow, tint, indicator shape, overlay color, label style
  or padding, and no theme. Behind the on-screen keyboard the bar keeps the lower inset, which
  is the source's `maintainBottomViewPadding: true`, not its default (`NavigationBar.qml`,
  `NavigationDestination.qml`).
- **The on-screen keyboard:** by default `ViewInsets.bottom` takes the keyboard's height
  from Qt and assumes it docked at the screen's lower edge; it changes when Qt reports
  the keyboard, not frame by frame with the keyboard's animation as in the source, so what
  follows it animates itself (`Dialog` in the source's 100 ms). An app can assign the
  value frame by frame itself. On iOS Qt also scrolls the
  whole window so that the cursor is above the keyboard; that is Qt's and is not handled
  by the style (`src/material3/viewinsets/viewinsets.h`).
- **The page below a dialog, a sheet or a menu** stays in what assistive technology is told;
  the source hides it (flutter 3.47.9: `widgets/modal_barrier.dart:264`). Qt has no way to leave
  it out: `modal` only stops input (6.11.3).
- **Springs with Material 3 Expressive, against Compose Material 3,** from which only the
  choice of a spring for a part comes: the numbers are the original's `Springs`, computed by
  the original's simulation, which is done when the value is within 0.001 of its end and
  slower than 0.001 a second, where Compose's springs end at a threshold of what is seen;
  a way can therefore end some milliseconds earlier or later than Compose's. Compose places
  and sizes in whole pixels of the screen, here the numbers are the spring's. A level or a
  scheme that changes while something is on its way holds from the next way on.
  - `Switch`: the colors, the reactions, the size of a pressed thumb (28, grown in 100 ms;
    Compose's is 28 at once) and the drag are the original's; Compose's switch cannot be
    dragged.
  - `FilterChip`: Compose's selectable chip has no check mark of its own (an app gives it a
    leading icon while it is selected), so the fade of the leading room is on the original's
    check mark, which is still drawn in its 195 ms, and on the avatar. Compose has a second
    form of its filter chip, which it marks as the Expressive one: its shape changes by the
    fast spatial spring when it is pressed or selected, its two rooms open and close by that
    spring, and what is in them fades in and out by the default effects spring. Its springs
    carry a note in Compose's source that they are to be replaced, and its shapes are no
    motion; here the springs are those of Compose's other filter chip, and the shapes are
    not ported.
  - `NavigationBar`: the indicator grows from 0.4 of its width, the original's least, where
    Compose's grows from none; the colors go through the original's color arithmetic, where
    Compose's go through the Oklab color space; the indicator fades, where the original's is
    never translucent. The springs are those of Compose's `NavigationBar`. The bar that
    Compose marks as the Expressive one is another component, `ShortNavigationBar`, with
    other sizes and places and the default spatial spring for its indicator; it is not
    ported.
  - `BottomSheet`: the sheet's spring counts the share of the sheet above the edge, where
    Compose's counts pixels, so it rests within a thousandth of the sheet's height; where a
    drag settles is the original's rule (700 px/s, or below the half), where Compose has a
    distance of 56 and a velocity of 125; the scrim of a dragged sheet goes below the half
    for the same reason. Where that rule and Compose's fling disagree (a sheet below its
    half that is thrown upwards closes here), the spring gets no velocity. A sheet takes no
    drag while it opens, also one that is opened again while it closes, which Compose's
    takes. A sheet that is thrown down is closed, and lets the pointer through, when it has
    reached the edge and its scrim has gone, where Compose dismisses the sheet at the edge
    and the scrim with it. A sheet whose level changes to Material 3 Expressive while it is
    shown has Qt's estimate of the velocity at its next release, and the tracker's from its
    next showing on. Compose's partially expanded sheet and its predictive back are not
    ported.
  - `StandardBottomSheet` and `DraggableScrollableSheet` move as with Material 3: the sheet
    is the framework's widget with its own physics, and Compose's sheet of a scaffold
    (springs for showing, hiding and settling) would replace those. `SideSheet` is from
    Material's Android library, and Compose Material 3 has no side sheet.
  - `CheckBox`: Compose bends the check into the dash; here the one is drawn back and the
    other drawn. Compose's box does not shrink on its way, and its colors go through the
    Oklab color space.
  - `RadioButton`: Compose draws its dot smaller by half the ring's stroke; the radii are the
    original's.
  - `TabBar`: Compose's indicator does not follow the pages under a finger, and its tab row
    has no pages; a scroll that is begun anew on its way begins from rest, as in Compose,
    where the indicator keeps its velocity.
  - `Menu`, `SnackBar`, `Tooltip`: not scaled (see above). Qt takes no opening of a menu
    while it closes (6.11.3), so only a `SnackBar` and a `Tooltip` turn round from closing.
  - `TextField`: a color that changes on its way goes on from the color shown and from rest,
    where Compose's keeps a velocity; Compose's label also changes its text style on the way,
    the original's is scaled. The hint, also a `SearchBar`'s, has Compose's opacities, so a
    field with the focus that is emptied has its hint back at once, where the original's
    fades in within its 20 ms.
- **BottomSheet:** as wide as the room whatever its content; the velocity at the end of a
  drag is Qt's estimate (with Material 3 Expressive that of Compose's tracker); it closes where material_ui asks a `PopScope` first; no
  coupling with a `DraggableScrollableSheet` inside it, no shape, elevation or animation
  style (`BottomSheet.qml`).
- **StandardBottomSheet:** as wide as the room whatever its content; the page gives it its
  room, where the source's `Scaffold` lays it out itself. Only the persistent sheet,
  `Scaffold.bottomSheet`: no `showBottomSheet` (the sheet that slides in and is dragged
  away), no scrim over the body and no shrinking floating action button above 70 %, no
  reset of the sheet on "back", no keyboard inset, no elevation, of the shape only the
  `radius` of the upper corners, and of the constraints only `maxWidth`
  (`StandardBottomSheet.qml`).
- **DraggableScrollableSheet:** the sheet and a list inside it are not coupled: the source
  moves the sheet through the list's scroll position, grows it to its largest size and then
  scrolls the list; here a drag that begins on a `Flickable` that can scroll is the list's at
  every size, and any other drag on the sheet moves it. Without `snap` the sheet stays where
  the drag ends, where the source lets it coast. Two fingers on a touchpad drag it only on
  macOS, where Qt tells the phases of the scroll; when they lift in the move, the first event
  of the system's momentum still moves the sheet, since Qt does not tell it from a move of
  the fingers. The velocity at a release is that of Android's tracker, not the source's
  estimate for iOS and macOS. A finger drags after 18 px on every device, where the source
  takes the touch slop that Android tells. No `DraggableScrollableActuator`, no
  notifications (`sizeChanged()` instead), no `shouldCloseOnMinExtent`
  (`src/material3/draggablescrollablesheet/DraggableScrollableSheet.qml`).
- **SideSheet** (against mdc-android, its origin): the scrim follows the sheet's progress,
  since neither origin says how it fades (Android's window manager dims the window); the
  modal sheet slides its whole way, its width and its margin, where Android translates the
  window by its width, so that a detached sheet leaves nothing showing; the drag begins
  after the style's slops, more than 1 px with a mouse and 18 px with a finger, as the
  bottom sheet's, where the library's drag helper takes Android's 8 dp for every pointer;
  the velocity at the release is Android's `VelocityTracker`'s from the events' times, as the
  swipeable list item's (`gesture/pointervelocity.h`), and the library's threshold of 500 device
  pixels a second is taken at the density 3.0, as the swipeable list item's, 500 / 3, about 167
  logical pixels a second (decision 0025); a press on a sliding sheet stops it only once it
  becomes a drag; the site gives no place above or below the header's elements, so the
  header begins at the top; the site's actions do not add up (16 above, a 40 high button
  and 24 below are 80, not their 72), so the bar keeps 72 with 16 above the buttons and the
  24 is not used; no divider, no callbacks beyond
  `sheetState` and `progress`, no predictive back (`src/material3/sidesheet/SideSheet.qml`).
- **Tooltip:** not moved while shown when an ancestor of the target moves; a finger on a
  disabled target is also seen where another item covers the target, and is watched by an
  item without an area in an ancestor: Qt's layouts, positioners and containers are passed
  over, types made of them too, but a layout an app writes itself gets one more child while
  a target in it is disabled (not with `triggerMode: Tooltip.Manual`); the press of a button
  below a long press is canceled when the finger is lifted, not when the long press is
  recognized; nested tooltips both show for the mouse; no rich message, decoration, text
  style, constraints, theme or haptic feedback (`src/material3/tooltip/Tooltip.qml`).
- **Few texts of the library:** it carries the source's English texts, marked for
  translation, only where a part needs a name or a tooltip: "Back" and "Close" of
  `BackButton` and `CloseButton`, "Show menu" of `PopupMenuButton`, "Delete" of the delete
  button of a `FilterChip`, "Dismiss" of the
  bottom sheet's drag handle, "Expanded", "Collapsed", "double tap to collapse" and "double tap
  to expand" of `ExpansionTile` (docs/decisions/0018). The source's "Popup menu", the
  "Dismiss" of the dialog's and the menu's barrier and the snack bar's "Close" are not
  added yet. An app sets `Accessible.name` or `text` where it needs them; the snack bar's
  close icon is named through the button that `closeIconItem` lies in.
- **No `draggedOpacity`** in `StateLayers` and **no `Shapes.largeTop`**: the Material 3
  code of the pinned source uses neither (`src/material3/state/statelayers.h`,
  `src/material3/shape/shapes.h`).

## Build and test

Requirements: Qt 6.9 or later with Qt Quick Controls, Qt Quick Shapes, Qt Quick Layouts and
Qt Shader Tools, CMake 3.21 or later, Ninja; for iOS, Xcode. Tested with Qt 6.11.3 only, on
macOS and in the iOS Simulator; 6.9, which brought `SafeArea`, is the minimum the build
declares and is not tested. The paths below assume Qt in `~/Qt/6.11.3`.

### macOS

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build-macos
ctest --test-dir build-macos --output-on-failure
cmake --build build-macos --target all_qmllint     # qmllint over the module, the gallery and the tests

open build-macos/examples/gallery/Material3Gallery.app
```

The gallery lists one page per subject and has two controls for the whole window, the
brightness and the platform. It uses this style without a fallback: what is not ported yet
shows up as Qt's Basic control. At its start it logs one line with the style in use.

### iOS Simulator

Qt 6.11's iOS kit has an x86_64 simulator slice only, so the gallery runs in a simulator
with an iOS 17 runtime (under Rosetta on Apple silicon):

```sh
~/Qt/6.11.3/ios/bin/qt-cmake -S . -B build-iossim -G Xcode \
  -DCMAKE_OSX_SYSROOT=iphonesimulator -DCMAKE_OSX_ARCHITECTURES=x86_64 \
  -DQT_HOST_PATH=$HOME/Qt/6.11.3/macos
xcodebuild -project build-iossim/Material3.xcodeproj -scheme Material3Gallery \
  -configuration Debug -sdk iphonesimulator -arch x86_64 CODE_SIGNING_ALLOWED=NO build

xcrun simctl install booted build-iossim/examples/gallery/Debug-iphonesimulator/Material3Gallery.app
xcrun simctl launch --console-pty booted com.example.material3.gallery
```

For a device, configure with `-DCMAKE_OSX_SYSROOT=iphoneos -DCMAKE_OSX_ARCHITECTURES=arm64`,
your own `-DMATERIAL3_DEVELOPMENT_TEAM=<team id>` and
`-DMATERIAL3_GALLERY_BUNDLE_ID=<com.yourdomain.gallery>`, and build without
`CODE_SIGNING_ALLOWED=NO`. The automated tests are not built for iOS.

On an iPhone with a 120 Hz display the gallery runs at up to 120 Hz, as the original's
apps do there: Qt's display link asks for no frame rate on its own, so the gallery asks
for it before its application object exists (`examples/gallery/ios/refreshrate.mm`), and
its Info.plist carries `CADisableMinimumFrameDurationOnPhone` (`examples/gallery/ios/Info.plist.in`).
The style itself sets no frame rate.

### The gallery with the original's scrolling

For a comparison with the counter gallery (`tools/gallery_reference`) on a phone, the
gallery can scroll its pages with the scroll physics of the original instead of Qt Quick's
`Flickable` ([decision 0020](docs/decisions/0020-gallery-scrolling-as-a-build-setting.md)):
configure it with the source directory of the related project qt-native-extras, whose
`PlatformScroller` then scrolls every list of the gallery, popups included:

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DMATERIAL3_GALLERY_NATIVEEXTRAS=<directory of qt-native-extras>
```

The same option works for iOS. At its start the gallery then logs a line per page and popup
with the scrollers it gave it (`GalleryScrollers: 1 scroller on AppBarPage`). The page
stack is then the `PageNavigator` of that project, with the original's page transition and
back swipe ([decision 0021](docs/decisions/0021-each-page-has-its-app-bar-and-the-page-stack-is-a-build-setting.md)). Only the
gallery links the other project; the style and its tests never do.

### CMake options

| Option | Default | Effect |
|---|---|---|
| `MATERIAL3_BUILD_TESTS` | on when built on its own | Build the tests in `tests/auto` (needs Qt Test and Qt Quick Test). Not when cross-compiling |
| `MATERIAL3_BUILD_EXAMPLES` | on when built on its own | Build the gallery in `examples/gallery` |
| `MATERIAL3_BUILD_COMPARE` | on when built on its own | Build the capture program of the image comparison in `tools/compare/capture`. Not when cross-compiling |
| `MATERIAL3_BUILD_PIPELINES` | on when built on its own | Build the program that lists the ways of drawing Metal has to build pipelines for, in `tools/pipelines`. macOS only |
| `MATERIAL3_SOURCE_DIR` | empty | An unpacked `material_ui` at the pinned version (the directory that holds its `pubspec.yaml`), for the tests that check values against the source. The build does not need it |
| `MATERIAL3_COMPOSE_SOURCE_DIR` | empty | The unpacked sources jar of Compose Material 3 at the pinned version (the directory that holds `commonMain/`), the origin of what Material 3 Expressive has that the original lacks. No test reads it yet: what comes from there is checked by the tests of the components against numbers |
| `MATERIAL3_DEVELOPMENT_TEAM` | empty | iOS: Apple Development team ID for signing the gallery |
| `MATERIAL3_GALLERY_BUNDLE_ID` | `com.example.material3.gallery` | Bundle identifier of the gallery |
| `MATERIAL3_GALLERY_NATIVEEXTRAS` | empty | The source directory of qt-native-extras: the gallery scrolls with its `PlatformScroller` (decision 0020) and moves its pages with its `PageNavigator` (decision 0021) |

### Checks against the source

Three tests compare what was ported with the source itself and need it on the machine:
the archive named in `cmake/SourcePin.cmake`, unpacked. Without `MATERIAL3_SOURCE_DIR`
CTest reports them as skipped.

```sh
~/Qt/6.11.3/macos/bin/qt-cmake -S . -B build-macos -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DMATERIAL3_SOURCE_DIR=<directory of the unpacked material_ui>
cmake --build build-macos
ctest --test-dir build-macos -R 'icons/table|icons/drawings|tokens/source' --output-on-failure
```

- `icons/table`: the table of icon names is what `tools/icons/gen_icons.py` writes from
  the source's `icons.dart` and the lists of the icon fonts.
- `icons/drawings`: every icon is measured against the original's drawing, and the result
  is what the lists in `tools/icons` say (`tools/icons/check_drawings.py`). Besides the
  source it needs the icon font of the Flutter SDK, which is not in this repository, named
  by the environment variable `MATERIAL3_SOURCE_ICON_FONT` when the test runs, and the
  Python package Pillow; without either it is skipped too. See
  [tools/icons/README.md](tools/icons/README.md).
- `tokens/source`: the values of `Durations`, `Easings`, `Springs`, `Shapes`, `Elevations`
  and `StateLayers` are those on the cited lines of the source (`tools/token_reference`).

## Repository layout

| Path | What |
|---|---|
| `src/material3` | The QML module `Material3`, made of parts: one directory each (`theme`, `controls`, ...) |
| `tests/auto` | The automated tests, one directory per part |
| `examples/gallery` | The gallery app: one page per subject in `pages/` |
| `tools` | Tools that compare this port with the original: reference data (`color_reference`, `token_reference`, `spring_reference`, `shape_reference`, `icons`), reference images (`golden`), the image comparison (`compare`), the counter gallery built from the original (`gallery_reference`) and the comparison of motion with Compose Material 3, step by step (`compose_reference`); and the check that the table of Material 3 Expressive answers for every part (`expressive_coverage`) |
| `cmake/SourcePin.cmake` | The versions of the sources this project is ported from |
| `third_party` | Copies of other projects' code, each with its license: the color library |
| `docs/decisions` | Why things are the way they are |

How to add a part, a test or a gallery page is in [CONTRIBUTING.md](CONTRIBUTING.md).

## License

BSD 3-Clause, see [LICENSE](LICENSE). The project is a port of Flutter's Material library
(BSD 3-Clause, Copyright 2013 The Flutter Authors); the ported files are marked in their
headers.

Parts that come from elsewhere, each described in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md):

- The color library that computes a color scheme from a seed color, a copy of Google's
  material-color-utilities in `third_party/material_color_utilities/`, under the Apache
  License 2.0 (its `LICENSE` file).
- The icon fonts: four font files of Google's Material Design icons, unchanged, in
  `src/material3/icons/`, under the Apache License 2.0
  (`src/material3/icons/MaterialDesignIcons_LICENSE.txt`).
- Constants and re-implemented calculations from Skia (BSD 3-Clause), in the shadow, in
  the stroke of an outline and in the layout of text lines.
- Two Roboto font files under `tools/golden/fonts/`, used only by the image comparison and
  not part of the library.

What an app that ships this project reproduces, in its documentation or its license
screen: `LICENSE`, `THIRD_PARTY_NOTICES.md` and the license texts that file points to
(`third_party/material_color_utilities/LICENSE`,
`src/material3/icons/MaterialDesignIcons_LICENSE.txt`).

Qt is not included; it is available under commercial and open-source licenses. Check
[Qt's licensing page](https://www.qt.io/licensing/).
