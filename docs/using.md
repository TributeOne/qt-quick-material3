# Using the style in an app

How an app links the module and selects the style, and what it has from it: the theme, the safe
area, the on-screen keyboard, the first picture, text, the singletons and the items.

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

### Qt's garbage collector

Before Qt 6.12.2 an object of a QML file can lose its functions and properties while it is in
use. Since Qt 6.8 the engine looks for what is in use in steps, between events, and misses an
object that gets another parent meanwhile
([QTBUG-152364](https://bugreports.qt.io/browse/QTBUG-152364)). That is a fault of Qt and not of
a style, but the popups of a style are such objects. You recognize it by the warning
`Cannot find member data`, or by a `TypeError` that says that a function which is there
`is not a function`; a dialog can then stay open. It comes seldom and in changing places. Seen
with Qt 6.11.3, for which no fix is announced.

Qt's switch makes the engine collect in one go. Set it before the first QML engine:

```cpp
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 2)
    if (!qEnvironmentVariableIsSet("QV4_GC_TIMELIMIT"))
        qputenv("QV4_GC_TIMELIMIT", "0");
#endif
```

The price is a longer pause for each collection, which grows with what the engine holds: in the
tests of one app on a Mac it was 5 ms in the middle and 13 ms at most. Measure it on your slowest
device while a list scrolls. The style does not set the variable, since it holds for the whole
process; the gallery and the test programs of this repository do.

To look for such objects in an app, start it with `QV4_GC_TIMELIMIT=1` and
`QV4_MM_CROSS_VALIDATE_INCREMENTAL_GC=1`: Qt then prints a `Cross Validation Error` for each one
it missed. Rare crashes in `QV4::GCStateMachine::transition` may have the same cause; that is
not proven.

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
| `Theme.colorSchemeSeed` | A color to compute the color scheme from. Default unset: the fixed baseline scheme. The one of an image: [`ImageSeed`](#imageseed) |
| `Theme.colorSchemeVariant` | How the scheme is computed from the seed, the original's `dynamicSchemeVariant`: `Theme.TonalSpot` (the default), `Theme.Fidelity`, `Theme.Monochrome`, `Theme.Neutral`, `Theme.Vibrant`, `Theme.Expressive`, `Theme.Content`, `Theme.Rainbow`, `Theme.FruitSalad`. `Theme.Monochrome` has no color at all, `Theme.Rainbow` colorful accents on grey surfaces. Without a seed it has no effect. `Theme.Expressive` is this palette and not Material 3 Expressive, which `Theme.styleVariant` switches on |
| `Theme.colorSchemeOverrides` | Colors for single roles in the place of the scheme's own, by the names of `Theme.colorScheme`: `({ primary: "#007aff", onPrimary: "white" })`. The other roles stay as they are, `surfaceTint` too, which does not follow a new `primary`. They hold in light and dark: bind them to `Theme.dark` where the two differ. A map set further down replaces the inherited one, `({})` takes it away. Default empty |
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
| `Theme.motionScheme` | Which of the two sets of springs moves the components of `Theme.Material3Expressive`: `Theme.ExpressiveMotion` (the default: they overshoot and bounce into place) or `Theme.StandardMotion` (they ease into place with little bounce). No effect with `Theme.Material3`, whose components move by durations and curves, but on a component that Material 3 Expressive brought and that is the same in both levels (`MaterialButtonGroup`, `SplitButton`, `FloatingActionButtonMenu` with its button, the floating toolbars), which moves by it in both: by the scheme that is set, and with `Theme.Material3` by the standard scheme where none is set, as the plain theme of Compose Material 3 has it. Not a property of the original, which has both sets and nothing that chooses between them. See `Springs` under [Singletons](#singletons) |
| `Theme.iconSet` | Which icons are drawn: `Theme.MaterialIcons` (the default, the original's) or `Theme.MaterialSymbolsRounded`, for every icon below the item it is set on, those the components set themselves included. See `Icon` under [Items](#items). Not a property of the original; decision 0038 |
| `Theme.tooltips` | Whether the tooltips below the item watch the mouse and the finger at all. Default `true`: the original's tooltips. An app on a phone (or a tablet) sets it to `false`: then no mouse over a target and no finger on it shows a `Tooltip`, the tooltip of a component (the `tooltip` of an `IconButton`, a `BackButton`, a `NavigationDestination`, ...) is never made, and a long press is the target's own, held (`pressAndHold`) and released, no longer taken by the tooltip. The message stays the target's `Accessible.description` (or the name of an `IconButton` without text), so assistive technology still reads it. `open()` of a `Tooltip` still shows it. A tooltip that is shown when it turns `false` hides. Not from the original's `ThemeData`, which has no such switch |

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

#### ImageSeed

`ImageSeed` finds the seed color of an image, as the original's `ColorScheme.fromImageProvider`
does, for a theme in the colors of a cover:

```qml
Item {
    // without a seed while there is no image, and for one without a color that suits
    Theme.colorSchemeSeed: cover.seedColor.a > 0 ? cover.seedColor : undefined

    ImageSeed {
        id: cover
        source: "file:///music/cover.jpg"
        fallbackColor: "transparent"
    }
}
```

| Property | Meaning |
|---|---|
| `source` | The image: a local file or a resource (`file:`, `qrc:`, on Android also `assets:` and `content:`). Any other URL is an error: nothing is fetched from a network. A relative URL is resolved as that of an `Image` |
| `seedColor` | Read-only. Not a valid color without a source and after an error; as a seed that is none, the baseline scheme. While another source is loading it stays the last one's, so a theme goes from one image to the next without the baseline scheme in between |
| `status` | Read-only: `ImageSeed.Null`, `ImageSeed.Ready`, `ImageSeed.Loading`, `ImageSeed.Error` (a warning says why) |
| `fallbackColor` | What `seedColor` is for an image without a color that suits a scheme, as a grey one. Default: the original's, `#4285f4`. `"transparent"` tells such an image from a blue one |

The image is read and computed with on another thread. C++ code calls
`Material3::imageSeedColor(image)` (`color/imageseedcolor.h`) with a `QImage`, on any thread.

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
insets themselves, a `Dialog` not with `useSafeArea: false`; `BottomSheet` does with
`useSafeArea` those at the top and the sides; its
content minds the one at the bottom. An `AppBar` takes the window's insets wherever it is:
a bar that is not at the window's top has `primary: false`. A `BottomAppBar` and a
`NavigationBar` do the same at the lower edge.
A `NavigationRail` does it at the top, at the bottom and at its side; it has `topPadding: 0` below
an app bar and `bottomPadding: 0` above a bar at the lower edge.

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
What `bottomMargin` covers counts as not shown, so the two are never added up. So does what
`topMargin` covers: a page that scrolls behind a bar at its top gives its `Flickable` the bar's
height there, and a line above comes out from under the bar.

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
the style is missing ([its README](../tools/pipelines/README.md)).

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
- Beside the fifteen styles stand their emphasized variants, the type styles of Material 3
  Expressive for bold, selected or otherwise emphasized text:
  `Theme.textTheme.titleMediumEmphasized`, and the same for the other fourteen
  (`displayLargeEmphasized` to `labelSmallEmphasized`). An emphasized style is its baseline
  style in a heavier weight and in nothing else: 500 where the baseline has 400 (the display,
  headline and body styles and `titleLarge`), 700 where it has 500 (`titleMedium`,
  `titleSmall` and the label styles). Size, line height, letter spacing, family, color,
  `Theme.textScale`, `Theme.nativeTracking` and `Theme.nativeLineHeight` are the baseline
  style's. They are there in both levels of `Theme.styleVariant`: the original has them in
  the text theme of `Typography.material2025`, which an app chooses apart from a
  component's variant, and whose fifteen baseline styles are those of Material 3, number for
  number. No component uses one by default, in the original or here; they are for an app's
  own texts, and are built when the first of them is read.

  ```qml
  Label {
      text: qsTr("Selected")
      font: Theme.textTheme.titleMediumEmphasized.font
      lineHeight: Theme.textTheme.titleMediumEmphasized.pixelLineHeight
  }
  ```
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
  `Slider`'s value indicator at 1.3 (a `RangeSlider`'s are not clamped), the text of `MaterialBanner` and its one action beside it
  at 1.5. What follows the scale beyond the text, as in the original: the default paddings and
  the gap to the icon of `TextButton`, `FilledButton`, `OutlinedButton`, `ElevatedButton` and the segments of
  `SegmentedButton` (the original's `ButtonStyleButton.scaledPadding`); the padding beside the
  label of a chip, 8 that become 4 at 2, and the square of its avatar and its check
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
list is [tools/icons/differing.txt](../tools/icons/differing.txt); the reasons are in
[decision 0014](decisions/0014-icon-fonts-from-material-design-icons.md).

`Theme.iconSet: Theme.MaterialSymbolsRounded` on the window draws every icon with
[Material Symbols Rounded](https://github.com/google/material-design-icons) instead, those the
components set themselves included, and may change while the app runs. The names stay the same; the
style in a name counts nothing there. An icon is outlined, and filled with the suffix `_filled`:

```qml
IconButton { icon.name: "bookmark_border"; selectedIcon: "bookmark_filled"; checkable: true }
```

`AnimatedIcon` follows the set too.

With Material Icons `_filled` is the icon without it, unless the source has a name that ends so
(`home_filled`). The fonts are in the library only with the CMake option
`MATERIAL3_SYMBOLS_ROUNDED`, which an app sets before it adds this project; without it the round
font of Material Icons draws them, with a warning. The names of Material Symbols work with the
set too, but not without it, and are not mirrored in a right-to-left layout
([decision 0038](decisions/0038-material-symbols-rounded-as-a-second-icon-set.md)).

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
