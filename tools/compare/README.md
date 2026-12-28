# compare

Checks the port against the original, scene by scene. A scene is a small piece of UI
on a box of a fixed size: a row of color swatches, a button, an open menu. The
reference under `tools/golden/reference/` holds a picture and a measure file for every
scene, state, platform and theme; it was generated with the Material library of
Flutter (package `material_ui` 1.14.0) by `tools/golden`. This tool builds the same
scenes with the `Material3` style, captures them the same way and compares.

Three pieces:

- `capture/`: the program `material3_capture` (C++, Qt Quick). It loads the Qt scenes,
  puts each into a state and writes `qt.png` (the scene's box at the device pixel ratio
  of the reference, 3) and `qt.json` (the rectangles of the scene's parts).
- `scenes/`: the Qt scenes, one QML file each.
- `compare.py` with `m3compare/`: runs the capture program and compares what it wrote
  with the reference: the rectangles of the parts, the pixels outside text and icons,
  and text and icons by their mean color and ink ratio (glyphs are never compared
  pixel by pixel). Python 3, standard library only.

## Build the capture program

```sh
# with the style (builds the library from the repository root into the build folder)
~/Qt/6.11.3/macos/bin/qt-cmake -S tools/compare/capture -B tools/compare/capture/build -G Ninja
cmake --build tools/compare/capture/build

# plain: no style and no Qt Quick Controls, for the self-test of the tool
~/Qt/6.11.3/macos/bin/qt-cmake -S tools/compare/capture -B tools/compare/capture/build-plain -G Ninja \
    -DMATERIAL3_CAPTURE_PLAIN=ON
cmake --build tools/compare/capture/build-plain
ctest --test-dir tools/compare/capture/build-plain
```

Qt 6.9 or newer, with its private headers: the program links `Qt6::GuiPrivate` and uses
two headers of Qt's platform abstraction, `qpa/qwindowsysteminterface.h` and
`qpa/qwindowsysteminterface_p.h`, for two things. It gives
its window the focus inside the process (`QWindowSystemInterface::handleFocusWindowChanged`
with synchronous delivery), so that focus states do not depend on which application is
active on the desktop. And it drops what the desktop reports about the program being the
active application (`QWindowSystemInterfacePrivate::installWindowSystemEventHandler`), so
that a held press does not end when another application is activated: Qt Quick takes
every held pointer away from its item when the application turns inactive. Private headers
are bound to the Qt version; this was checked with Qt 6.11.3 only, and configuring stops
with a message when the module is missing. They are used in this tool alone, never in the
library. The self-test runs in both flavors; it shows small windows for a moment. Rebuild the styled flavor after a change of the library: the
style is linked into the program.

A build from the repository root includes this folder with `-DMATERIAL3_BUILD_COMPARE=ON`
(the styled flavor, on the library of that build) and passes `MATERIAL3_CAPTURE_TESTS`
through, which adds the self-test to that build's `ctest`.

## Run a comparison

```sh
python3 tools/compare/compare.py --capture tools/compare/capture/build/material3_capture
python3 tools/compare/compare.py --capture tools/compare/capture/build/material3_capture --only 'icon/*'
```

`compare.py` runs the capture program once per platform and theme, then prints one
line per capture with its verdict and the number that is worst against its limit:

| Verdict | Meaning |
|---|---|
| `passed` | everything is inside the limits |
| `deviation` | a rectangle, the pixels or a text or icon is outside its limit |
| `not-implemented` | there is no Qt scene file for this scene yet |
| `failed` | the scene did not load, printed a QML warning, or files are missing; or the capture program skipped it, because it needs the clipboard and the clipboard could not be saved (see `clipboard` below) |

Everything lands in `tools/compare/out/` (ignored by git):

- `report.md`: the table of the run.
- `<component>/<scene>.<state>.<platform>.<theme>/qt.png`, `qt.json`: the capture.
- `.../diff.png`: the reference in grey, different pixels in red, the rectangles left
  out of the pixel comparison (text and icons) tinted blue.
- `.../report.json`: every number of that capture and the limits in effect.

For a deviation, look at `qt.png`, the reference picture
(`tools/golden/reference/<component>/<scene>.<state>.<platform>.<theme>.png`) and
`diff.png` side by side, then read `report.json`. Limits are changed on the reference
side only (a scene's `tolerance` in the generated `index.json`), never here.

Pictures are taken at the device pixel ratio the reference names (`"dpr"` in its
`index.json`): 3, on both sides, see
[decision 0013](../../docs/decisions/0013-comparison-at-pixel-ratio-3.md). The screen
itself has to report that ratio, because the style's shadows read it from the screen.
Nothing has to be set for it: on a display with another ratio the capture program starts
itself again with the `QT_SCALE_FACTOR` that makes up for it (3 on a 1x display, 1.5 on a
2x display). A `QT_SCALE_FACTOR` of the caller's is left as it is, and when it gives
another ratio the program stops with exit code 2. `--measures-only` compares the
rectangles without a screen.

While a run lasts, a small window is in the top left corner of the screen. It does not
take the keyboard focus: the program gives its window the focus inside its own process
only, so the focused states do not depend on which application is active on the desktop,
and several runs can be started at the same time. They show their windows one after the
other, so that the window of one never covers that of another; a run fails when another
one keeps its window open for more than a minute. With `-platform offscreen` there is no
window and nothing to wait for.

The module docstring of `compare.py` is the full manual of its options, files and
tolerances. The capture program on its own:

```
material3_capture --index <index.json> --scenes <dir> --out <dir>
                  --target-platform <ios|macos|android|linux> --theme <light|dark>
                  [--font <roboto|system>] [--font-dir <dir>]
                  [--only <glob over scene ids>] [--measures-only]
```

(or `--series` in the place of `--index`: see "Series" below)

Exit code 0: everything captured or not implemented; 1: a capture failed; 2: the run
could not start (arguments, index, fonts, device pixel ratio). Qt's own options work
too, `-platform offscreen` together with `--measures-only` among them. With
`MATERIAL3_CAPTURE_TRACE=1` in the environment the program writes to stderr what
happens to the capture window and to the target: every event and what the input guard
did with it, changes of the focus window and of the application state, the grabs of
the touch, and the target's `pressed` and `down` with the call stack of a press that
ends.

## Write a scene

The scene `<component>/<scene>` of `tools/golden/reference/index.json` is the file
`tools/compare/scenes/<component>/<scene>.qml`. There is no list to add it to: a scene
without a file is `not-implemented`, a scene with a file is captured. The original of
every scene is in `tools/golden/lib/scenes/`; the Qt scene builds the same layout with
the same part names. A file whose name starts with a capital letter is a helper of
that folder's scenes (`color_roles/Swatches.qml`).

The name of a helper has to differ from every scene file of its folder by more than
letter case: `Levels.qml` beside `levels.qml` is one file on a file system that ignores
case (the default on macOS and Windows), so one of the two is lost there, silently.
Name the helper after what it is (`elevation/ElevationSurface.qml` beside `level_0.qml`).
Where the file system keeps both, configuring the capture program fails for such a pair.

```qml
// SPDX-License-Identifier: BSD-3-Clause

import QtQuick
import QtQuick.Controls
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(button.background),
            label: text(button.contentItem)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Button {
        id: button

        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        text: "Label"
    }
}
```

- **`Scene`** (from `Material3Compare`, described at the top of
  `capture/qml/Scene.qml`) is the root. The program gives it the size from the index
  and sets `sceneState`, `platform` (`"ios"`, `"macos"`, `"android"`, `"linux"`) and `theme`
  (`"light"`, `"dark"`) before it completes. The window around it already has
  `Theme.brightness`, `Theme.platform` and `Theme.fontFamily` set, so a scene sets none
  of them. The application reports the opposite of the run's theme as its color scheme
  (dark in a light run, light in a dark one), whatever the desktop's appearance is. The
  references do not depend on the desktop, so a building block must not either: content
  that took its brightness from the application's color scheme instead of from the theme
  in effect (a popup that gets its theme only when it opens) shows the wrong brightness
  in every run and deviates, instead of matching by chance on a desktop whose appearance
  happens to be the run's theme. The offscreen platform ignores this and reports no color
  scheme, which changes no measure. It fills its whole box with `Theme.colorScheme.surface` itself and centers
  its content unless the original says otherwise.
- **Platform of a scene:** a few reference scenes are rendered on another platform
  than the one the port shows them on: the Material text selection toolbar, handles
  and magnifier carry `android` although the port also shows them on ios, and the
  desktop context menu carries `linux` although the port shows it on macos. The
  scene's notes in `index.json` say so, and the Qt scene is still captured with the
  platform the index lists.
- **`parts`** are what the measure file lists, under the names the original uses:
  `surface(item)` for a painted box, `text(item)` for a line of text, `icon(item)` for
  an icon. A part is the item's whole box, mapped to the scene. So a text part has to
  be an item that is exactly the line: the box of the line's layout (its line height),
  not the ink of the glyphs and not a padded label; its baseline is reported with it.
  The baseline is the item's `baselineOffset` mapped to the scene like the box, so a
  scale between the item and the scene scales the distance below the box's top too.
  An icon part is the square of the icon's size. A part may be an item inside a popup.
  In a state with a time point a part is clipped to the scene's box, as in the
  reference: of a part that is partly outside (a snack bar rising from the bottom
  edge) only the rect inside is reported, its baseline unchanged, and a part that is
  not in the scene at all fails the capture. A settled state reports the whole box.
- **`target`** is the item the program hovers, focuses and presses, at its center.
- **`clipboard`**, declared on the scene's root where the original's harness holds a
  clipboard (`property string clipboard: "Clipboard text"`, as in
  `scenes/text_selection/ToolbarScene.qml`): the program puts that text on the clipboard,
  or empties it for an empty text, once the scene is created and before its first frame.
  A scene without it finds the clipboard as the scene before left it. In a window on the
  desktop that is the user's clipboard: the program saves every format of it when the run
  starts and puts it back when the run ends, also after a failed scene and after SIGINT,
  SIGTERM or SIGHUP, which end the run after the capture under way. A crash or SIGKILL
  leaves the scene's text there. Where a format cannot be read back (its data is empty)
  or there is no clipboard, the program leaves it alone and reports such scenes as
  `skipped`, with the reason, and ends with 1 (the guard
  `tests/shared/clipboardkeeper.h` of the repository, which the test programs share).
- **`pressPoint`** moves the press away from the center: a point in the target's own
  coordinates, counted from its top left corner (`pressPoint: Qt.point(24, 16)`, as in
  `scenes/ink/ink_well_offset.qml`). The touch of `pressed-<ms>` and `released-<ms>` goes
  down there. It is `null` by default, which is the center.
- **States the program drives:** `enabled` (nothing), `hovered` (a mouse pointer moves
  onto the target), `focused` (the target gets keyboard focus as the tab key gives
  it), `hovered_focused` (both: the focus first, then the mouse pointer),
  `pressed-<ms>` (a touch goes down at 0 and is held), `released-<ms>` (down at 0,
  up at 200 ms, the time counts from the up). The press is a touch on every platform,
  as in the reference, so that no hover mixes into it: hover visuals must not react to
  a touch. A focused state whose target has no active focus at the end fails. A press
  that ends before the program lifts the touch (the scene disables the pressed control,
  for example) is not the state: the capture is taken again, and fails when the press
  is lost three times in a row.
- **States the scene handles:** every other name is only handed over as `sceneState`:
  `disabled`, `selected`, `error`, `open` and whatever the original defines. The scene
  builds itself accordingly, in bindings.
- **`pointerTarget`** is for a state of the scene's own that needs the mouse on an item:
  the second item of a menu the scene opens, for example. The scene binds it by state
  (`pointerTarget: sceneState === "item_hovered" ? secondItem : null`); it is `null` by
  default. When the state has settled and the property names an item, the program moves
  the mouse pointer onto the center of that item and lets the scene settle once more
  before the capture. The item may be inside a popup of the window. A state with a time
  point and the states the program drives leave it alone.
- **Time:** a state that ends in four digits is a time point in milliseconds of
  animation time (`pressed-0150`, `open-0100`), exact to the millisecond. A state
  without them is captured settled, 3000 ms after it was applied; a scene with an
  endless animation therefore only has timed states. Animations, Animators, Behaviors,
  Transitions and `Timer` follow that clock. Delays Qt takes from the wall clock (a
  tooltip's delay, press and hold) do not, so no state can depend on them. The text
  cursor would blink on the wall clock too; the program switches the blinking off, so
  the cursor of a focused text field is in every picture.
- **Popups** have to open inside the window (`popupType: Popup.Item`). The picture is
  what the window shows in the scene's box; a popup with a window of its own is not in
  it.
- **Fonts:** text is set in the family `Theme.fontFamily` names (Roboto, loaded from
  `tools/golden/fonts`, which holds nothing else; the icon fonts are the library's own).
  A bare `Text` item does not inherit a font in Qt Quick, so a scene uses `Label`
  (the style gives it the theme's font and the `onSurface` color) or sets
  `font: Theme.textTheme.<style>.font` on the `Text`. A scene that sets a font of its
  own names the family: the default font differs between the platform plugins, a
  named family does not.
- **Centering:** `anchors.centerIn` snaps to whole pixels, the original centers between
  pixels too. A scene that centers something sets `anchors.alignWhenCentered: false`
  beside it; otherwise x or y can be off by up to half a pixel against the reference.
- **Text styles:** a line of text in a style other than bodyMedium is a `Label` with
  the style set as a whole, the line height next to the font: `font: style.font`,
  `lineHeightMode: Text.FixedHeight` and `lineHeight: style.pixelLineHeight`, with
  `style` being `Theme.textTheme.<style>` (`scenes/type_scale/Line.qml` does it this
  way). `pixelLineHeight` is the line height in whole pixels, as the original lays its
  lines out. The style's `Label` then puts the glyphs into the middle of the line with
  the singleton `TextLeading`; a scene with a `Text` of its own sets the two paddings
  itself: `topPadding: TextLeading.topPadding(font, lineHeight, verticalAlignment)` and
  `bottomPadding: TextLeading.bottomPadding(...)` with the same arguments.
- **Text alignment:** a text part stays aligned to the top of its item, the default, and
  the scene places the item (`Line.qml` centers the label, not the text in a larger
  label). A text aligned to the center or the bottom of its own item is drawn in the
  right place but reports the baseline of Qt Quick, which is off by up to the whole
  pixels the line has beyond the font (`src/material3/typography/textstyle.h`), and the
  measure file would carry that.
- **Tokens only:** colors, radii, elevations, durations and sizes come from the library
  (`Theme.colorScheme`, `Shapes`, `Elevations`, `StateLayers`, `Durations`, `Easings`,
  `Icon`, the controls). The library is what is under test: a value copied from the
  reference tests nothing. Only the scene's own layout (the size of a swatch, a gap)
  is written as a number, as the original does. When a building block is missing, the
  scene is not written and stays `not-implemented`.
- A QML warning or a `console.warn()` fails the capture. Format the file with
  `qmlformat`.

## Series: the motion of a scene as stop motion

The comparison of motion with the original it was ported from, Material's library for
Jetpack Compose, lies in `tools/compose_reference`. The capture program writes the Qt side
of it in a mode of its own:

```
material3_capture --series <tracks dir> --scenes <dir> --out <dir>
                  [--only <glob over scene ids>]
                  [--target-platform <ios|macos|android|linux>] [--theme <light|dark>]
                  [--font <roboto|system>] [--font-dir <dir>]
```

- **Tracks.** `<tracks dir>/<component>/<scene>.<scheme>/track.json` describes what the
  original played: the scene, the motion scheme (`expressive` or `standard`), the step of
  its clock (`stepMs`), the number of pictures (`frames`, at most 300: the pictures of a
  series are held in memory until its end), their device pixel ratio (`dpr`, the same in
  every track that `--only` leaves in the run), the size of the box and the parts with the
  color each is drawn in; and, where the track has them, `gesture`, the way of a finger
  that the original played before its first picture, and `still`, that the scene is
  expected to stand still (below). Everything else in the file is left unread.
- **Scenes.** The track of `<component>/<scene>` is played by
  `<scenes dir>/<component>/<scene>.qml`, one file for both schemes; a track without one is
  `not-implemented`. The scenes of the repository are in `tools/compose_reference/scenes`.
  The root is a `Scene` with two properties for this mode (`capture/qml/Scene.qml`):
  `triggered`, which the program turns true to set the motion off, and `markers`, the color
  of every part. The scene's markers have to be the track's parts, name by name and color
  by color, or the capture fails: the pictures of both sides are measured by these colors.
- **What is written.** `<out>/<component>/<scene>.<scheme>/frame_0000.png` and so on, and
  `series.json` with the track's header fields, `"source": "qt"` and the scene's markers as
  `parts`. The series of an earlier run in that folder is removed when the capture of its
  track starts, the header first: a capture that fails leaves no series. Picture 0 is the
  scene at rest before the trigger (settled like a state without a time point, so a scene
  may begin with something shown), picture k the scene k steps of `stepMs` after the
  trigger, to the millisecond. A scene that still changes after the settle time fails, and
  so does one in which no picture differs from picture 0: its motion has to begin with
  `triggered`. A track with `"still": true` is of a scene that is expected to stand still:
  it does not fail for that, and what moves all the same is in its pictures, for the
  comparison to show. `series.json` repeats `gesture` and `still` of the track.
  `<out>/captures.series.json` lists every track with its status, and the exit codes are
  those of the other mode.
- **Theme.** The window has `Theme.styleVariant: Theme.Material3Expressive` and the
  track's motion scheme as `Theme.motionScheme`. The platform is `android` and the theme
  `light` unless the options say otherwise: the original is a library for Android.
- **Trigger.** A change of state, as the original's side makes one: `triggered` turns true.
  Or, for a track with a gesture, the lift of a finger.
- **Gesture.** `"gesture": { "points": [[ms, x, y], ...] }` in a track: milliseconds of the
  gesture's own time from the touch-down on, and the place in logical pixels of the scene;
  at least two points inside the scene (x from 0 up to, and not with, its width, y
  likewise), the first at 0, each later than the one before it by whole milliseconds. The gesture is written once, in the original's scene
  (`tools/compose_reference/README.md`, "A gesture"); the QML scene does not repeat it and
  leaves `triggered` alone. After the settle time, with the scene at rest, the program puts
  a finger down at the first point and moves it through the others: a touch point, the
  same one that presses a target for `pressed-NNNN`, sent with the time of its gesture
  point instead of the wall clock's, since Qt computes a point's velocity from the times
  of its events. Before each move the animation time advances by the time since the point
  before, in steps of `stepMs` at most, as the original's clock runs its frames while a
  finger rests, and a frame follows every step and every event; Qt Quick's merging of the
  moves between two frames is off (`QML_NO_TOUCH_COMPRESSION`), so that every point
  reaches the scene. Something in the scene has to take the touch during the gesture, an
  item or a pointer handler that begins a grab of it: a capture in which nothing does
  fails, since a finger that reaches nothing leaves a scene at rest, which is what a scene
  with `"still": true` shows too. (That something took the touch does not say that it was
  the component the scene is about.) Picture 0 is taken with the finger down at the last point. The trigger is the
  lift there, at the time of the last point, without any time passing; picture k follows
  k steps of `stepMs` after it. A touch that Qt Quick or the scene takes away before the
  program lifts it makes the capture be taken again, as a lost press does.

## Limits

- **Wall-clock delays.** Only what runs on Qt's animation clock follows the time of a
  state. A tooltip's delay, press and hold and other delays Qt takes from the wall
  clock do not; no state can show them at a defined time.
- **Popups in their own window.** The picture is the content of one window. Scenes,
  and the style, open popups inside the window (`Popup.Item`); a popup that opens a
  window of its own is missing from the picture.
- **Text and icons** are compared by their box, mean color and ink ratio, not pixel by
  pixel: glyphs are rasterized differently by the two renderers.
- **Screen.** Pictures need a window that can be shown, on a screen that reports the
  device pixel ratio of the reference (3) after the program's own scale factor; measures
  alone (`--measures-only`) need neither. A display whose ratio is neither 1 nor 2 gets
  a factor with a fraction, and a scene whose box is then not a whole number of the
  display's pixels fails with the size or the ratio it got instead. Open point: the runs
  so far were on a 1x display (factor 3). A 2x display needs the factor 1.5, which Qt
  reports unrounded, but a full run on such a display has not been done yet.
- **Desktop focus.** The focus of a capture is given inside the process, and the program
  counts as the active application inside the process whatever the desktop says. The
  window is still a window on the desktop: it has to be exposed (no locked or sleeping
  screen), and a scene that opens a window of its own which takes the focus fails its
  capture. A capture during which the window was covered, for a moment only too, is taken
  again, and fails when that happens three times in a row.
