# golden

The reference this port is checked against: for every scene a picture and a
measure file, produced from the original implementation, the Flutter package
[`material_ui`](https://pub.dev/packages/material_ui) in exactly version
1.14.0 on the Flutter SDK 3.47.9. `tools/compare` compares a Qt capture of the
same scene against them.

What every scene shows, with its measures, time points and the place in the
package's source each number comes from, is in [SCENES.md](SCENES.md).

## Running

```sh
export MATERIAL3_GOLDEN_FLUTTER=/path/to/flutter-3.47.9/bin/flutter
tools/golden/generate.sh                      # every scene, rewrites reference/
tools/golden/generate.sh --only 'ink/*'       # only the scenes the glob matches
tools/golden/generate.sh --check              # fails when reference/ is not what a run gives
tools/golden/generate.sh --font system        # local only, see "Font"
tools/golden/generate.sh --impeller           # local only, see "Renderer"
```

The script refuses to run when the variable is unset or the SDK is not the
version in `FLUTTER_VERSION`. Generation is deterministic: two runs give
byte-identical files, which is what `--check` relies on.

## What is written

```
reference/index.json                                       the scene list, for both sides
reference/<component>/<scene>.<state>.<platform>.<theme>.png
reference/<component>/<scene>.<state>.<platform>.<theme>.json
```

- Pictures are 8-bit RGBA PNG at device pixel ratio 3 (see "Pixel ratio"). The scene box is filled
  with the opaque `surface` color; the component is centered unless the scene
  says otherwise.
- `state`: `enabled`, `hovered`, `focused`, `hovered_focused`, `disabled`,
  and names a scene defines for itself (`selected`, `error`, ...), which its builder builds.
  A state name that ends in a dash and four digits is a time point in
  milliseconds; every other state is captured settled (see "States and
  time").
- `platform`: `ios`, `macos`, `android`, `linux`. `theme`: `light`, `dark`.
  A scene declares the combinations it has; there is no full cross product.
  `android` and `linux` appear only where the package builds something there
  that it does not build on `ios` and `macos` (the Material text selection).
- A measure file lists the scene's parts by name with `kind` (`surface`,
  `text`, `icon`) and `rect` `[x, y, w, h]` in logical pixels from the scene's
  top left corner, rounded to three decimals. A `text` part is the layout box
  of the line (the line height, not the ink of the glyphs) and carries
  `baseline`, the distance from the scene's top to its first alphabetic
  baseline as it is painted. An `icon` part is the square box of the glyph.
  See "Measures".

## How a capture is made

The generator is a test file run by `flutter test`: headless, with a fake
clock and the software renderer.

- Theme: `ThemeData(fontFamily: 'Roboto', platform: <platform>)`, plus
  `brightness: Brightness.dark` for dark. Nothing else is set, so colors,
  density, text styles and paddings are the package's defaults for that
  platform. `debugDefaultTargetPlatformOverride` is set to the same platform
  while a capture runs.
- Widgets come from `package:material_ui/material_ui.dart`, never from the
  SDK's own `package:flutter/material.dart`.
- Shadows are drawn for real in every reference, which is what an app draws.
  The test binding switches shadows off by default (`debugDisableShadows`,
  `packages/flutter_test/lib/src/binding.dart:1079` of the SDK), and the
  framework then paints an outline in place of the shadow
  (`packages/flutter/lib/src/rendering/proxy_box.dart:2216-2227`). The
  generator sets `debugDisableShadows` to false for each capture and restores
  the value afterwards (`lib/capture.dart:249-250` and `470`).
- The blur of a shadow differs between renderers, so the elevation scenes
  need a tolerance of their own; it is set per scene in `index.json` once
  both sides are measured at the pixel ratio 3.
- The capture boundary sits above the app's Navigator and Overlay and has
  the size of the view, which is the size of the scene. Routes with their
  barriers, popup menus and snack bars are therefore in the picture, and
  their parts are measured like any other.
- On android the package's theme uses the `InkSparkle` splash. This port draws
  the `InkRipple` splash on every platform, so the `pressed-` and `released-`
  captures for android set `splashFactory: InkRipple.splashFactory`. Scenes
  this applies to carry a note in `index.json`.

## Pixel ratio

Every reference is made at the device pixel ratio 3, and the Qt side captures
at 3 as well. The reason is the shadow, and it is recorded in
[decision 0013](../../docs/decisions/0013-comparison-at-pixel-ratio-3.md):

- The test engine, `flutter_tester`, fixes the pixel ratio of its view at 3.0
  (`engine/src/flutter/shell/testing/tester_main.cc:80-98` of the SDK 3.47.9).
- A test can set the ratio of its view, and the framework then lays out and
  paints with it, but the engine does not learn of it: the setter changes the
  framework's value only (`packages/flutter_test/lib/src/window.dart:1046-1048`).
- `Canvas.drawShadow` takes the ratio from the engine's view metrics, not from
  the canvas (`engine/src/flutter/lib/ui/painting/canvas.cc:644-654`).

So in a picture made at another ratio the shadows belong to the ratio 3 while
everything else belongs to the ratio of the picture. Measured on the elevation
scenes: at the ratio 2 a shadow reaches 1.5 times as far below its surface as
at 3 (level 3: 20 against 13.33 logical px). At 3 the framework and the engine
agree, which is also what an app on a device has. The measure files are not
affected: their rects are logical pixels and were the same at 2 and at 3.

The ratio is the default of the generator and what `--check` compares. A
define of the test file, `GOLDEN_DPR`, sets another one for a trial; like
`--font system` it is for local folders only, never for `reference/`:

```sh
cd tools/golden
"$MATERIAL3_GOLDEN_FLUTTER" test --no-pub \
  --dart-define=GOLDEN_OUT=local/dpr2 --dart-define=GOLDEN_DPR=2 \
  test/generate_test.dart
```

## Renderer

The references are drawn by the test engine's software renderer (Skia, with
its deterministic mode), which is what `flutter test` uses by default
(`packages/flutter_tools/lib/src/test/flutter_tester_device.dart:113-115` of
the SDK). `--impeller` passes `--enable-impeller` to `flutter test`, so the
same scenes are drawn by Impeller, the renderer of an app on iOS. It writes to
`local/impeller/`, which is ignored, and cannot be combined with `--check`:
it is for looking at how far the two renderers differ (shadows, mostly), not
for the reference.

The help text of `flutter test` says that the option is ignored outside iOS
and Android. That does not hold for the test runner of the SDK 3.47.9: it
registers the option (`packages/flutter_tools/lib/src/commands/test.dart:80`)
and hands it to the test engine in place of the software renderer's flags
(`packages/flutter_tools/lib/src/test/flutter_tester_device.dart:113-115,
140-141`). Which Impeller backend the test engine uses on a Mac was not
established.

Measured on the elevation scenes at the pixel ratio 3 under the comparison's
standard rule, state `plain`, the whole picture of 128 x 112: in light the
elevations 1, 3, 6, 8 and 12 have 0.01 %, 0.01 %, 0.02 %, 0.92 % and 1.46 %
different pixels between the two renderers (largest channel delta 19 to 25);
in dark no pixel is different (largest delta 3). The measure files are
identical. To repeat it: `generate.sh --impeller --only 'elevation/*'` and
compare `local/impeller/elevation/` with `reference/elevation/`.

## States and time

These rules hold for both sides; the Qt scenes follow them too.

- **Settled states** (no time suffix) are captured after every animation has
  ended. A scene with an animation that never ends declares only time points.
- **Time points**: `<name>-<ms, four digits>`.
  - `pressed-<ms>`: a pointer went down on the center of the target that many
    milliseconds ago and is still held.
  - A scene may name another point for the pointer of `pressed-` and
    `released-` to go down at (`pressAt`), in logical pixels from the top
    left corner of the target; `ink/ink_well_offset` does.
  - `released-<ms>`: down at 0, up at 200 ms, captured that many milliseconds
    after the up.
  - Any other name (`open-0100`, `indeterminate-0500`): the scene starts what
    the name means while it is built, at t = 0, and the capture is taken
    exactly that long after the first frame of the animation.
- **Things that open** (dialog, popup menu, snack bar) are opened by the scene
  right after its first frame. Their settled states are captured with the
  opening animation ended; a time point counts from the first frame of that
  animation.
- **A popup menu at a time point has only the part `container`**: the box of
  the menu surface as it is laid out at that time (it grows from its top end
  corner while it fades in). The entries (`item_<n>`, `label_<n>`, `divider`)
  are parts in the settled states only.
- **The barrier of a dialog is in the picture only**; it is no part.
- **A part that is still partly outside the scene at a time point** (a snack
  bar rising from the bottom edge) is measured as the rect that is inside.
- **Text selection** (`text_selection/*`, on `android`, where the package's
  Material controls are the default) is reached with a touch pointer the way
  a user reaches it: a tap puts the cursor and shows its handle, a tap on
  that handle shows the toolbar, a long press selects a word and shows
  handles and toolbar, and the magnifier is captured with the handle dragged
  48 px and the pointer still down. The clipboard is answered by the
  generator (text on it, or empty where the scene says so), never by the
  machine.
  These references are rendered with the platform `android`, where the
  package uses its Material selection controls; the port shows them on `ios`
  as well. The context menu of the desktop
  (`text_selection/desktop_toolbar`) is rendered with the platform `linux`,
  where the package uses its Material desktop toolbar; the port shows this
  menu on `macos`, because the package gives `macos` only its Cupertino
  toolbar. It is opened with a mouse: a double click selects the word, a
  secondary click opens the menu.
- **The pointer of `pressed-` and `released-` is a touch pointer on every
  platform**, also on `macos`, so no hover overlay mixes into them. There is
  no state for a mouse press.
- `hovered`: a mouse pointer rests on the center of the target.
- `focused`: keyboard focus, reached with the tab key, with the focus
  highlight in its keyboard mode on every platform (mobile platforms would
  otherwise not show it). A scene with several focusable widgets names the
  one to reach (`focusTarget`).
- `hovered_focused`: both at once. The target gets the keyboard focus as in
  `focused`, and once that has settled a mouse pointer comes to rest on its
  center as in `hovered`.
- **The cursor** of a focused text field is captured fully opaque, the start
  of its blink cycle. A field with text follows the platform when it gets the
  focus: `macos` selects the whole text, `ios` puts the cursor at the end.

## Measures

- **A `text` part is the layout box of the line**: the box of the paragraph,
  as high as its line height, not the ink of the glyphs. It is as wide as the
  laid out text where the component lets the line size itself (a button
  label) and as wide as the component makes it where it stretches the line
  (the title of a list tile fills the room between leading and trailing).
  `baseline` is the first alphabetic baseline. An editable line (the `input`
  of a text field) is the box of the editable, as wide as the field leaves
  it.
- **Rect and baseline are what is painted.** Both go through the transform
  between the line and the scene. Where a component scales a line (the
  floated label of a text field, scaled to 0.75), the rect is the scaled box
  and the baseline lies the scaled distance below its top: 12 high and
  10.102 below for a label that is 16 high with its baseline at 13.469
  unscaled.
- An `icon` part is the box of the glyph: a square of the icon's size, also
  where the icon is laid out in a larger box (the prefix icon of a text
  field).
- A `surface` part is the box that is painted. Where a component takes the
  pointer in a larger box, that one is the part `tap_target`; on platforms
  where the theme does not pad, both are the same rect.
- **Parts of a progress indicator are computed**, since nothing of it has a
  box of its own. Linear: `track` is the whole bar, `indicator` the painted
  bar from 0 to the value; indeterminate, `indicator` and `indicator_2` are
  the two moving lines, each left out while it is not painted. Circular:
  `indicator` is the bounding square of the full circle including its
  stroke, whatever part of the circle is painted.
- **Text selection**: `handle`, `handle_start` and `handle_end` are the
  bounds of the painted drop (the 22 px circle and its square corner under
  the handle's rotation), not the larger box that takes the pointer. The
  toolbar's `button_<n>` and `label_<n>` are the buttons that are painted,
  in their order; `overflow` is the "more" button and exists only where the
  buttons do not fit. The magnifier's `container` is the lens without its
  shadow.
- A part may exist in some captures only (the error text of a text field,
  the `selection` of a focused field on `macos`); the measure file of the
  other captures does not list it. `selection` is the union of the painted
  highlight boxes.

## Font

Every committed picture is set in Roboto on every platform, so that both sides
rasterize the same font file. The test engine starts without any asset font
and with a box font as its default, so the generator registers every family
itself:

- `Roboto` from `fonts/Roboto-Regular.ttf` and `fonts/Roboto-Medium.ttf`, the
  two weights the M3 type scale uses. The two files and the license text
  beside them, `fonts/Roboto_LICENSE.txt`, are taken unchanged from the
  artifact cache of the Flutter SDK 3.47.9
  (`bin/cache/artifacts/material_fonts/`).
- `MaterialIcons` from the Material Icons font the Flutter SDK ships in its
  artifact cache (`bin/cache/artifacts/material_fonts/MaterialIcons-Regular.otf`
  of the SDK 3.47.9). The generator loads it from the SDK it runs with at
  generation time; the file is not stored in this repository.

So the committed pictures contain text set in Roboto Regular and Roboto Medium
and glyphs of that Material Icons font, and nothing of another font.

One place needs help to get there. The buttons of the text selection toolbar
set a text style without a font family, and the theme's font family does not
reach them: an app shows their labels in the default font of the system
(Roboto on android). The test engine's default font is its box font and
cannot be replaced, so the `text_selection` scenes build the toolbar as the
package does, with the one change that the labels name the family Roboto.
See `lib/scenes/text_selection.dart`.

`--font system` is for looking at the difference on a Mac only: it leaves the
font family of the theme alone for `ios` and `macos`, registers the Mac's
system font under the family names the package's typography asks for there
(`CupertinoSystemDisplay`, `CupertinoSystemText`, `.AppleSystemUIFont`), and
writes to `local/`, which is ignored. Its files say `"font": "system"`.
Scenes that declare one platform because their Roboto output cannot differ are
captured on that platform only in this mode too.

Limits, both accepted: `--font system` captures a scene only on the platforms
it declares, and `--check` together with `--only` compares just the files that
run generated; files of removed scenes are found by a full `--check` only.

## Adding a scene

A scene is a `Scene` value in a file under `lib/scenes/` (one file per
component), listed in `lib/scenes.dart`:

```dart
Scene(
  id: 'ink/ink_well',
  states: const <String>['enabled', 'hovered', 'pressed-0150'],
  parts: <Part>[Part.surface('container')],
  builder: (SceneContext context) => Material(
    key: partKey('container'),
    color: context.colors.surfaceContainer,
    child: InkWell(key: targetKey, onTap: () {}, child: const SizedBox(width: 160, height: 56)),
  ),
)
```

(The real `ink/ink_well` also gives the `InkWell` an overlay color, as the
package's M3 components do; see [SCENES.md](SCENES.md).)

- `size` defaults to 240 x 120, `platforms` to `ios` and `macos`, `themes` to
  `light` and `dark`. A scene that cannot differ by platform names one
  (`macos`).
- A part is found by `partKey(<name>)` unless it brings its own finder. The
  part names are the ones the Qt scene has to deliver too.
- Helpers for parts inside a component: `inside(of, matching)` (a label or
  icon below the target), `materialOf(of)` (the Material a button paints),
  `Part.tapTarget()` (the outer box of the target), `part.only({...})` (a part
  of some states) and a rect adjustment for parts painted inside a larger box.
- `targetKey` marks the widget that is hovered, focused and pressed.
- `pressDelay` is the time after which the target takes the touch of `pressed-`
  and `released-` for a press, where its tap competes with another gesture. The
  harness draws a frame there; without it the animation of the press would begin
  in the captured picture.
- `pressAt` is the point the touch of `pressed-` and `released-` goes down
  at, measured from the target's top left corner (default: its center). A
  run fails when the point is outside the target.
- `AtStart(onStart: ...)` runs a callback right after the first frame, to
  open a dialog, a menu or a snack bar at t = 0.
- `drive` lets a scene reach a state of its own after it was built, with
  `driver.settle()`, `driver.hover(finder)`, `driver.press(position)` (a
  touch pointer that stays down) and `driver.tester` for taps and long
  presses.
- `clipboard` is the text on the clipboard while the scene is captured (none
  by default).
- `part.orAbsent()` leaves a part out of a capture in which nothing is found
  for it. `platformBound` marks a scene that exists on its declared
  platforms only; the every-platform run skips it.
- The builder reads the state from its context: `context.disabled`,
  `context.selected`, `context.error`, `context.time`, or `context.state`.
- A run fails when a part is missing, matches more than one widget or leaves
  the scene box.
- `tolerance` overrides comparison tolerances for the scene and needs a
  `reason`.
- `notes` are free remarks that are copied into `index.json`.

### One platform or several

A scene declares more than one platform only where the output differs. To find
out, capture every scene on all three platforms into a scratch folder and
compare the files:

```sh
cd tools/golden
"$MATERIAL3_GOLDEN_FLUTTER" test --no-pub \
  --dart-define=GOLDEN_OUT=.run/every --dart-define=GOLDEN_EVERY_PLATFORM=true \
  test/generate_test.dart
```

The stage 0 scenes (color roles, type scale, shapes, elevation, ink, icons)
came out byte-identical on `ios`, `macos` and `android` this way, so each
declares `macos` only; the scenes that were cut say so in their notes. Text
does not differ because the font family is overridden, and a bare `InkWell`,
`Material` or `Icon` reads no platform. Components differ where the theme's
visual density, its tap target padding or a platform's own behavior comes in.
