# compose_reference

Plays motions of the original, Compose Material 3, as stop motion: a scene is played with a
stopped clock in fixed steps, and a picture is written after every step. The Qt side does the
same with the port, and a Python program measures both series and compares them. This is the
reference for what Material 3 Expressive takes from Compose Material 3
([decision 0032](../../docs/decisions/0032-material-3-expressive-as-a-second-level.md)):
which spring of a motion scheme moves which part of a component, seen in motion.

The program repeats nothing of the original. It is a test of an Android library, run on the
JVM under [Robolectric](https://robolectric.org) with its native graphics: the components
are the ones of the library's artifacts, drawn by Android's renderer, without a device and
without an emulator.

| File | What |
|---|---|
| `build.gradle.kts`, `settings.gradle.kts`, `gradle.properties` | The build: the libraries at the pinned versions, the test's settings |
| `gradlew`, `gradle/wrapper/` | The Gradle wrapper |
| `src/test/kotlin/com/example/composereference/Scene.kt` | What a scene is; the clock's numbers and the screen |
| `src/test/kotlin/com/example/composereference/ScenesTest.kt` | Plays every scene with every motion scheme and writes its series |
| `src/test/kotlin/com/example/composereference/Series.kt`, `SeriesTest.kt` | The header of a series and which series fail for showing no motion, with their tests |
| `src/test/kotlin/com/example/composereference/scenes/` | The scenes, one file per component, and `Scenes.kt`, the list of all; `CornerSlit.kt`, which shows a corner radius as a height and a wave as a place in one column ("Writing a scene") |
| `scenes/<component>/<scene>.qml` | The Qt scenes, which `--scenes` takes: one QML file per scene for both motion schemes, its root a `Scene` with `triggered` and `markers`. The capture program of `tools/compare` plays them, with the gesture of their track where it has one ([its README, "Series"](../compare/README.md#series-the-motion-of-a-scene-as-stop-motion)) |
| `scenes/shared/` | What the Qt scenes of several components use: `CornerSlit.qml` and `ColumnSlit.qml`, the Qt side of `CornerSlit.kt` |
| `compare_series.py`, `m3series/` | The comparison: measures the series of both sides and compares them (Python 3, standard library only) |
| `tests/` | The tests of the comparison, on series they draw themselves |
| `reference/<component>/<scene>.<scheme>/track.json` | The original's tracks: what was measured in its series. Checked in |
| `reference/<component>/<scene>.<scheme>/expectations.json` | The deliberate differences of that scene and scheme, where there are any |

## Versions

Compose Material 3, Compose Foundation, Compose Animation and Compose UI are the versions of
`cmake/SourcePin.cmake` (`MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION`,
`MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION`, `MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION`,
`MATERIAL3_PIN_COMPOSE_UI_VERSION`). `build.gradle.kts` reads them from that file, requires
exactly them, and stops when one is missing. Compose's test library is a part of Compose UI
and has its version. Every series names the versions it was made with.

The versions of the build's own tools (the Android Gradle plugin, the Compose compiler
plugin, Robolectric, `compileSdk`, Gradle) are written in the build files and in
`gradle/wrapper/gradle-wrapper.properties`; the Android level that Robolectric runs the
test as is written in `ScenesTest.kt` (`@Config(sdk = ...)`). They are no pins of the port;
Compose at the pinned version sets their lower bounds.

## Running

Needs a JDK 21 and the Android SDK with its licenses accepted, named by the environment
variables `JAVA_HOME` and `ANDROID_HOME`. The build installs the platform it compiles
against by itself. Gradle and the libraries are downloaded at the first run.

```sh
tools/compose_reference/gradlew -p tools/compose_reference testDebugUnitTest
tools/compose_reference/gradlew -p tools/compose_reference testDebugUnitTest \
    -PcomposeReference.only='switch/*'      # only the scenes the glob matches
```

Every series is one test, named like its directory (`switch/on.expressive`), so a failure
names the scene and the motion scheme. The task writes its series at every run. A glob that
matches no scene is an error; `*` stands for any text and `?` for one character, as in the
`--only` of `tools/compare`.

The run fails when

- a scene is larger than the screen, or a picture has not the scene's size times the device
  pixel ratio;
- all pictures of a series are the same, or the last one is the same as the first (a scene
  that ends where it started says so with `endsChanged = false`): a capture that shows
  nothing of the motion does not pass silently. A scene that is expected to stand still
  says so with `still = true` and is not failed for it.

## What is written

Below `build/reference/`, one directory per scene and motion scheme:

```
<component>/<scene>.<scheme>/series.json
<component>/<scene>.<scheme>/frame_0000.png
<component>/<scene>.<scheme>/frame_0001.png
...
```

for example `switch/on.expressive/`. `series.json`:

```json
{
  "scene": "switch/on",
  "motionScheme": "expressive",
  "source": "compose",
  "stepMs": 8,
  "frames": 84,
  "dpr": 3,
  "size": [120, 80],
  "parts": {
    "thumb": { "color": "#FF00FF" },
    "track": { "color": "#00FFFF" }
  },
  "versions": {
    "composeMaterial3": "...",
    "composeFoundation": "...",
    "composeAnimation": "...",
    "composeUi": "..."
  }
}
```

- `motionScheme`: `expressive` or `standard`, the motion scheme of the theme the scene was
  played in (`MaterialExpressiveTheme(motionScheme = ...)` with `MotionScheme.expressive()`
  or `MotionScheme.standard()`).
- `stepMs`: the animation time between two pictures: 8, and 16 in a scene with a gesture
  ("The clock").
- `frames`: the number of pictures. `frame_0000.png` is the scene before the trigger; then
  one picture follows after every frame of the clock: the lead-in allowance of 8 frames and
  the scene's duration divided by `stepMs`.
- `gesture`, only in a scene that has one, between `size` and `parts`: the way of one
  finger, `{ "points": [[0, 120, 200], [16, 120, 184], ...] }`, each point the
  milliseconds from the touch-down on and the place in logical pixels of the scene
  ("A gesture").
- `still`, only when it is true, at the same place: the scene is expected to stand still
  after its trigger.
- `size`: the scene's width and height in logical pixels. Every picture is this size times
  `dpr`, the device pixel ratio, which is 3 as in the image comparison
  ([decision 0013](../../docs/decisions/0013-comparison-at-pixel-ratio-3.md)).
- `parts`: what is followed through the pictures, each with its marker color. A part is
  found in a picture by this color, which nothing else in the scene has.
- `versions`: the pinned versions the series was made with, for the record. A track
  carries the block on: there it says what was measured, as `tools/golden/FLUTTER_VERSION`
  does for the image reference. It is no second place for the pin, which is
  `cmake/SourcePin.cmake` alone.

The pictures are 8-bit RGBA PNG of the scene's box: white, with the component on it.

The reference pictures are never checked in: `build/` is ignored. What is checked in is
what was measured in them, the tracks of the parts, written by the Python part.

## The clock

- The test clock of Compose is stopped (`mainClock.autoAdvance = false`) and advanced frame
  by frame. A frame is 16 ms, and the test library at the pinned version cannot be told
  another length.
- Animations run at half speed: a `MotionDurationScale` of 2 in the context of the
  composition. A frame of the clock is then 8 ms of animation time, the `stepMs` of a
  series. Measured on the switch, the samples of such a run are exactly the ones of a run at
  full speed at the same animation times.
- After the trigger a few frames pass before the first frame of the animation: three for a
  state that changes in the composition, one more for a component that first opens a window
  of its own. They are not scaled and are part of the series; a comparison aligns two
  series on the first motion. For them a series has 8 frames more than its duration needs.
- Before the first picture the clock runs freely until the scene is at rest, so a scene may
  start from something that has to settle first (an open sheet).
- An animation without an end (a wave that moves on, the cycle of an indeterminate
  indicator) that begins while the clock runs freely is cancelled by the test library and
  does not begin again by itself (Compose UI Test,
  `androidMain/androidx/compose/ui/test/ComposeUiTest.android.kt:573-580`: "if
  (mainClockImpl.autoAdvance) { throw CancellationException("Infinite animations are
  disabled on tests") }"). So the run before the first picture comes to rest with such a
  component in the scene, and the first picture shows it where its animation would begin.
  On the stopped clock such an animation runs, when something starts it after the first
  picture ("Writing a scene").
- The test uses the first `runComposeUiTest`, which the test library marks as superseded
  by the one in its package `v2`. The facts above are measured with the first one.
- A scene with a gesture is played at full speed, a `MotionDurationScale` of 1: a frame of
  the clock is 16 ms of animation time there, and so is its `stepMs`. What settles a thing
  that a finger lets go runs at full speed whatever the scale says: the fling behavior
  that snaps to an anchor sets the scale to 1 for its animation (Compose Foundation,
  `gestures/snapping/SnapFlingBehavior.kt`, `fling`: `withContext(motionScaleDuration)`,
  which is `DefaultScrollMotionDurationScale`), as a scroll's fling does. At half speed
  the sheet that was let go would move 16 ms per picture and everything else in the scene
  8 ms. Measured on the modal bottom sheet: thrown down, it moves as its spring does with
  the velocity of the release in steps of 16 ms.

## A gesture

A scene whose motion begins when a finger lets go has a `gesture`: the points the finger
goes through, written once, in the scene of this side. The series' header carries them, the
track takes them over, and the capture program of the Qt side reads them from the track
and plays them; the QML scene does not repeat them.

- **The points.** `[ms, x, y]`: milliseconds of the gesture's own, real time from the
  touch-down on, and the place in logical pixels of the scene. The first point is the
  touch-down at 0, the last one is where the finger is lifted. Times are whole frames of
  the clock, 16 ms, apart, so that every point is one event of one frame.
- **What is recorded.** The drag is preparation: the finger goes down and through the
  points before the first picture, which shows it still down at the last point. Lifting it
  there, at the time of the last point, is the trigger; then one picture follows per frame,
  as in every series.
- **Time.** An event has the time of its point: the test library counts the times of its
  events from the clock's time at the touch-down, in the milliseconds the scene gives
  (`moveTo(position, delayMillis)`, `ui-test`, `InputDispatcher.kt`: `currentTime`,
  `advanceEventTime`), and before it sends an event it moves the clock by the time since
  the event before (`AndroidInputDispatcher.android.kt`, `flush`:
  `advanceClockTime(event.eventTime - lastDispatchedEventTime)`, which is
  `mainClock.advanceTimeBy(millis, ignoreFrameDuration = true)`). These are real
  milliseconds, which `MotionDurationScale` does not stretch: the scale divides the play
  time of an animation (Compose Animation, `SuspendAnimation.kt`,
  `doAnimationFrameWithScale`), not the time of an event. The velocity of the finger is
  computed from the times and places of the events (Compose UI,
  `input/pointer/util/VelocityTracker.kt`), so it is that of the gesture as it is written,
  and it is handed to the spring unchanged. The lift has the time of the last move: the
  clock does not move between the first picture and the lift.
- **The Qt side** does the same: its events have the times of the points, the animation
  time moves by the time between two points before the later one is sent, in steps of
  `stepMs` at most, and the lift comes at the time of the last point ([its README, "Series"](../compare/README.md#series-the-motion-of-a-scene-as-stop-motion)).
- **No two equal steps while the thing follows the finger.** The original does not hand on
  a move at which the finger is at the same place of the dragged thing as at the move
  before, and it is when the thing has just moved by as much as the finger moves now
  (Compose UI, `input/pointer/HitPathTracker.kt`, `Node.buildCache` with
  `hasPositionChanged`; `ComposeUiFlags.isTriggerMoveEventsWhenLocationHasNotChangedEnabled`
  is off at the pinned version). A finger that goes on by the same whole number of pixels
  frame after frame loses every second move that way: measured on the modal bottom sheet,
  six steps of 24 took the sheet down by 72 and not by 144. A real finger does not move by
  the same fraction of a pixel twice. A gesture therefore changes its step from point to
  point where the dragged thing follows it: slower and slower, or faster and faster. A
  finger that goes faster and faster by the same amount each frame is on a parabola, which
  the original's velocity tracker fits exactly.
- **The distance before a drag begins** is not the same on both sides. The original's is
  the platform's touch slop: 16 dp in the runs of this tool, where Robolectric sets it
  (4.18.1: `ShadowViewConfiguration.TOUCH_SLOP`), and 8 dp in Android itself
  (`config_viewConfigurationTouchSlop`). The port's is its own. A gesture that first goes
  where the thing cannot follow, an open sheet upwards, is past it on both sides before the
  thing moves, and both then follow the finger from the turn on
  (`scenes/BottomSheetScenes.kt`).
- **A finger that rests before the lift** does so in three points far apart, 160 ms, where the
  scene is not about that. Qt gives a point that is reported once more at the
  same place the way of its last move over the time since the event before (Qt 6.11.3:
  `qeventpoint.cpp`, `QMutableEventPoint::update()` and `setTimestamp()`), and `Flickable` takes
  the mean of its last three velocities: with a point in every frame of the rest, or with a
  single one, a list went on by 10 pixels where the original stood. That is a difference of the
  thing itself and no matter of the scene. Where the port follows the original in it, as a
  `SliverAppBar` with `snap` does, one more point after 160 ms is enough
  (`scenes/TopAppBarScenes.kt`), and the scene fails when it no longer does.
- **Where the thing goes** after the lift depends on thresholds of the place and of the
  velocity, on both sides, and they are not the same ones. A scene chooses its points so
  that the outcome is the same by every rule of both sides, and names the rules beside its
  points.

## What a picture shows

The scene's content lies in a white box of exactly the scene's size, at the top left of the
screen, and a picture shows this box and nothing else. While the activity is the only
window, the box is captured by itself. A dialog or a popup is a window of its own, which
such a capture does not show: while one is open, all windows are captured together as the
screen shows them, one over the other, and the box is cut out of that picture.

A component that lays itself out in the screen and not in the box, as a modal bottom sheet
does in its dialog, needs a scene of the screen's size (`SCREEN_WIDTH_DP`,
`SCREEN_HEIGHT_DP` in `Scene.kt`), so that the box and the screen are the same rectangle.

## Writing a scene

A scene is a `Scene` (`Scene.kt`) in the file of its component below `scenes/`; a new file
adds its list to `scenes` in `scenes/Scenes.kt`.

```kotlin
private val thumb = Part("thumb", Color(0xFFFF00FF))

Scene(
    id = "switch/on",
    widthDp = 120,
    heightDp = 80,
    durationMs = 600,
    parts = listOf(thumb),
) { state ->
    Switch(
        checked = state.triggered,
        onCheckedChange = {},
        modifier = Modifier.align(Alignment.Center),
        colors =
            SwitchDefaults.colors(
                checkedThumbColor = thumb.color,
                uncheckedThumbColor = thumb.color,
            ),
    )
}
```

- `id` is `<component>/<scene>`, lowercase with underscores.
- The size is in whole dp and at most the screen's.
- `durationMs` is the animation time that is recorded, a multiple of 8 ms (of 16 ms in a
  scene with a gesture) and long enough for the motion to come to rest.
- A part is painted in its marker color through the component's own parameters, in every
  state alike, so that it does not blend on its way; the color is opaque, pure (`#FF00FF`,
  `#00FFFF`, ...) and used for nothing else in the scene. Everything else is the
  component's default.
- The content is laid out in the box (a `BoxScope`) and reads `state.triggered`, false at
  first.
- The trigger starts the motion after the first picture. By default it sets
  `state.triggered`. A scene may give another one, any action on the test
  (`ComposeUiTest`): a click with `performTouchInput`, for example.
- A scene whose motion begins when a finger lets go gives a `gesture` and no trigger
  ("A gesture"): `gesture = gesture(Triple(0, 120, 200), Triple(16, 120, 184), ...)`.
- A press that is held is a trigger: `performTouchInput { down(center) }` on the component,
  which puts a finger down and leaves it there. The Qt scene has no finger for it: it sets
  the button's `down` with `triggered`, which is what the style reads of a pressed button
  (`scenes/ButtonGroupScenes.kt`, `scenes/button_group/MarkedGroup.qml`). Setting `down`
  clicks nothing and checks nothing: a press that is to select is a gesture.
- A corner radius is no box. A scene that follows one paints the container in the marker
  color and covers it but for a slit of 1 at the end with the corner: the part is what
  the slit shows, and its height falls as the radius grows (`Modifier.cornerSlit` in
  `scenes/CornerSlit.kt`, with the formula; `CornerSlit` in `scenes/shared/` for the Qt
  scene, imported by `import "../shared"`). Both lie on the component itself, in its own
  coordinates.
- The original's cover of a slit lies over all that its component draws, its content too.
  A part inside such a component is drawn once more over the cover, at the place it has
  in that frame (`Modifier.iconOver` in `scenes/SplitButtonScenes.kt`: the block in the
  place of the trailing button's icon). The Qt scene needs none of that: its cover is a
  child of the container and lies under the content
  (`scenes/split_button/MarkedSplitButton.qml`).
- A wave that moves on leaves the box of its line as it is: the box is the line's two ends
  and how far the whole wave goes up and down. A scene that follows the wave shows the
  component a second time, in another marker color and covered but for a slit of 1 at a
  fixed place: the part is what crosses that column, and its y goes up and down as the
  wave moves through and with the wave's amplitude (`Modifier.columnSlit` in
  `scenes/CornerSlit.kt`; `ColumnSlit` in `scenes/shared/`; `scenes/WavyProgressScenes.kt`).
- A motion without an end needs a start that both sides have. The original's stands in
  the first picture ("The clock"), and the scene sets it off with the trigger: by a
  parameter that starts it again (the speed of a wave, 0 before the trigger and the
  default from it on), by making the component anew (`key(state.triggered)`), or by
  composing it only from the trigger on. The Qt scene keeps the port's at rest until the
  trigger: by the speed of the wave, 0 before the trigger and the default from it on, or
  by an indicator that is not visible before, which does not move. That is the
  original's way in the linear scenes and in the indeterminate ones, and another one in
  `circular_wavy/determinate_050` and `circular_wavy/amplitude_up`, where the original
  keeps its speed and is made anew, or begins its wave by itself, and the Qt scene
  switches the speed. `scenes/WavyProgressScenes.kt` says for each scene which.
- A slit across a wave lies on a slope of the wave as it stands, not on a crest: at a
  crest the course of y is the same forwards and backwards, and a wave that ran the
  other way would pass (`PHASE_AT` in `scenes/WavyProgressScenes.kt`).
- Such a scene is recorded for as long as fits and ends where the comparison takes it to
  rest, if there is such a place: a wave of the linear indicator is recorded for
  1096 ms, when the slit shows its crest for the second time and the last three
  pictures differ by 0.04 logical pixels, where half a device pixel, 0.167, is the limit
  of a rest ("Limits", "A motion without an end").
- What the original draws from a value it reads while drawing (the progress of a progress
  indicator) is in the next picture, and what it animates from that value begins some
  pictures later ("Limits", "A jump before an animation"). A scene in which an animation
  follows a jump follows a slit in which the jump is not seen, and compares the places
  before and after a jump in a scene of its own, in which nothing is animated
  (`linear_wavy/progress_jump`). What the slit shows is then animated, with one
  exception, which jumps on both sides: the arc of `circular_wavy/amplitude_down`
  ("Limits", "The star and the morph").
- A block that stands for a part the port does not place on whole device pixels is an
  antialiased `Rectangle` (`antialiasing: true`): one without a radius is drawn with its
  edges on whole pixels, and would hide where between two of them the part is (the icon
  of the trailing button, which the port moves by an offset it does not round).
- What stands beside a part and is none has a color whose mixes with white are all far
  from every marker, pure green beside magenta for example: the antialiased edge of a
  shape is such a mix, and that of a color of the theme can be closer than a half to a
  marker and count as the part (the port's primary to magenta).
- A container that changes its size, and that the component lets lie over the edges of
  its own box (the container of a toggle floating action button on its way back), has a
  cover that reaches beyond it at the three sides without the slit, drawn where the
  container's size of that frame is known: on the original's side by the button's
  content, which stands in the container and has the same function of the same progress;
  on the Qt side by an antialiased child of the container. A cover of exactly the
  container's size leaves a rim of it free on both sides, on the original's because the
  modifier is given the size of the control, on the Qt side because the container's size
  is no whole number of device pixels (`scenes/FabMenuScenes.kt`, `MarkedToggle`;
  `scenes/fab_menu/MarkedToggle.qml`). The slit is 1 wide, as everywhere.
- Parts that fade side by side each lie over a strip in the tint of their own marker,
  the marker with 128 in the place of each 0, which reaches 2 beyond the part above and
  below: over it a part is found from a low opacity on, and the region the measuring
  looks at stays inside the strip, so the background it takes out is one color
  (`m3series/measure.py`, steps 2 and 3; the items of `fab_menu/menu_*`). A pixel is of
  the part once the channel that is 128 in the tint is 127. A picture has 8 bits a
  channel, so that is no fixed opacity: the port's item is still found at the opacities
  0.0051 and 0.0033, both drawn as 127 (`fab_menu/menu_collapse_3.standard`), where
  1/128 is 0.0078. Nothing with a
  shadow stands at such a strip: the button of those menus is a block of one color.
- The opacity of a part is no quantity: the measuring knows the box of a color. A second
  copy of the component over white, with all its parts in one color, shows one moment of
  it, the one at which a part is half opaque, as a step of that color's box (the part
  `column` of `fab_menu/menu_expand_3` and `fab_menu/menu_collapse_3`).
- When parts come one after the other, the box around all of them in one color is a
  quantity that steps at each of them: its height is compared frame by frame, where the
  first motion of a part of its own is only judged within `leadIn` frames ("Limits",
  "A part with a lead-in of its own"). That is the part `column`: over white in
  `fab_menu/menu_expand_3` and `fab_menu/menu_collapse_3`, over its tint in
  `fab_menu/menu_expand_6` and `fab_menu/menu_collapse_6`, where it is the only menu.
  `fab_menu/menu_expand_start_aligned` and `fab_menu/menu_expand_rtl` have none.
- Whether a part fades as one picture, with what lies on it, is told by a block on it
  whose color the part's color takes nothing from that white has not: a red block on a
  black part over white. Faded as one picture, at the opacity a, the block is a red and (1
  - a) white, as close to red as a, and is found while a is at least one half, exactly as
  long as the part under it. Faded by itself over the part, it is a red and (1 - a) of a
  grey, which is 1 - (1 - a)^2 close to red, and it is found down to an opacity of 0.293:
  a picture or two longer than its part. The part `icon` of `fab_menu/menu_collapse_3` is
  such a block, in the place of the icon of the item at the top of the second menu, which
  is black there (`scenes/FabMenuScenes.kt`, `itemIcon`, with the numbers that were
  written down before the scene was recorded). The other items of `fab_menu/menu_*` have
  an icon in their own color, which is not seen on an item that fades as one picture.
- Parts that lie on one another differ in one channel only. At the edge between two
  colors, and where a part is cut, a pixel is a mix of the two, and a mix of two colors
  that differ in two channels the opposite way lies between both and a third (magenta and
  cyan mix to a color near blue), within one step of 8 bits of counting as that third
  marker. So in `floating_toolbar/*` the blocks on a blue container are magenta and cyan
  and those on a red one yellow and black; a part on the white of the scene mixes with
  white, which is close to no marker (`scenes/FloatingToolbarScenes.kt`).
- What stands in a room that cuts it, and may stand at either end of that room, is a block
  that lies inside its item: the item of a toolbar's leading content is a box of 48 with a
  block of 24 in its middle. The room shows the block from one side, and at which place
  the block is seen says at which end the item stands. A block as large as the item would
  be the room itself.
- A scene's width in logical pixels is even where its pictures have 3 device pixels to
  one: the capture program of the Qt side makes no picture of an odd number of device
  pixels (718 for 717). A component that is to have an odd width has it inside such a
  scene (the bar of 239 in `flexible_bottom_app_bar/*`).
- A scene in which nothing is to move (a swipe that an open sheet does not follow) says
  `still = true`. Its series is written whatever it shows; a candidate that moves is then
  the finding ("Comparing"). This side does not check that the swipe reached the
  component; the Qt side checks that something in its scene took the touch.
- A gesture's points lie inside the scene: x from 0 up to, and not with, the width, y
  likewise. Both sides and the comparison refuse another one.
- Every scene is played with both motion schemes; a scene does not choose one.

Look up what a component offers in the sources of the pinned version, not from memory.

## Comparing

The Python program that measures the series and compares them is `compare_series.py`; its
manual is the docstring at its top. It finds every part in every picture by the part's
marker color, takes the box of it (centre x and y, width, height, in logical pixels), and
compares the course of these four numbers over the frames with the original's.

### One command

```sh
python3 tools/compose_reference/compare_series.py \
    --reference-root tools/compose_reference/reference \
    --capture tools/compare/capture/build/material3_capture \
    --scenes tools/compose_reference/scenes \
    --out tools/compose_reference/out
```

This runs the capture program of `tools/compare` in its series mode
([its README](../compare/README.md), "Series"), which plays every checked-in track's scene
with the port and writes the Qt series to `out/qt/`, and then compares each of them with its
track. The texts are drawn in the Roboto of `tools/golden/fonts`, or in the fonts of
`--font-dir`. `--only 'switch/*'` takes a part of the scenes. The capture program shows a window;
build it as its README says.

`--only` is a glob of Python's `fnmatch`: `*` for any text, `?` for one character and
`[...]` for one of a set. It is tried on `<component>/<scene>.<scheme>` and on
`<component>/<scene>`, so `switch/*`, `switch/on` and `*.standard` all select. The capture
program gets the same glob and tries it on `<component>/<scene>` only: with `--capture`,
select by scene, not by scheme.

Series that are already there are compared without capturing, and one pair by itself:

```sh
python3 tools/compose_reference/compare_series.py \
    --reference-root tools/compose_reference/reference \
    --candidate-root <qt series> --out tools/compose_reference/out
python3 tools/compose_reference/compare_series.py \
    --reference tools/compose_reference/reference/switch/on.expressive/track.json \
    --candidate <qt series>/switch/on.expressive --out tools/compose_reference/out/one
```

The exit code is 0 only when every pair passed. A scene the capture program does not have
yet is listed as `not-implemented` and fails nothing; a series that is missing without
`--capture` is `not-captured` and fails the run. An error of the comparison itself while
one pair is compared makes that pair `failed`, with the error in its line, and the run
goes on.

### Updating the tracks

The original's pictures are not kept, its tracks are. After a change of the pin or of a
scene, play the original again and write the tracks from the new series:

```sh
tools/compose_reference/gradlew -p tools/compose_reference testDebugUnitTest
python3 tools/compose_reference/compare_series.py \
    --write-tracks tools/compose_reference/build/reference \
    --to tools/compose_reference/reference
```

Every series gets its `track.json` at the same place below `reference/`: the header of
`series.json` unchanged, and for each part the four lists of its box over the frames,
rounded to 0.01. An `expectations.json` beside a track is left alone. A track whose series
is gone (a scene that was removed or renamed) is named and left as it is: delete it by hand.
Nothing is written when the `versions` blocks of the series are not all the same: series
left in `build/reference/` from an older pin would otherwise become checked-in tracks.
Read the diff of the tracks before checking it in; it is the change of the original's
motion in numbers.

### Expectations

Where the port differs from the original on purpose, `expectations.json` beside the track
says so, per part and quantity:

```json
{
  "thumb.x": { "mode": "normalized", "reason": "..." },
  "sheet.width": { "mode": "skip", "reason": "..." },
  "tolerances": { "absolute": 1.0, "reason": "..." }
}
```

| Mode | What is compared |
|---|---|
| `all` (the default) | The values themselves, the normalized course and jumps |
| `normalized` | The normalized course and jumps only: for a part that keeps another end position or size than the original |
| `normalized-clamped` | As `normalized`, with the original's progress kept between 0 and 1: for a quantity that the port keeps between its ends on purpose where the original goes beyond its end and comes back. A port that goes beyond its own end deviates. An original that ends where it begins has no such course, which deviates in this mode |
| `skip` | Nothing; with `"timeFrame": true` the time the quantity takes (below) |

A skipped quantity may still be asked for its time: `{"mode": "skip", "timeFrame": true,
"reason": "..."}`. Neither its values nor its course are compared, but when it begins to
change (the first frame that differs from frame 0 by more than half a device pixel) and
from when on it rests (the first frame from which on nothing differs from the last value by
more than that), each counted from its part's time zero: the port's two frames may be up
to `leadIn` frames earlier or later than the original's. It is for a part that is drawn
another way on purpose, in the same time. The row then says passed or deviation, with the
four frames. A quantity that changes on one side only deviates. Such a quantity sets time
zero as a compared one does, so a part of which nothing else is compared still has its
lead-ins found and its late start judged.
The quantity also has to go somewhere as the original's does: its range over the port's
series is at least half of the original's, and where the original's last value differs
from its first, the port's does too, the same way. A port that hardly changes, or ends
where it began, deviates. What the values do between the begin and the rest is not judged.

Where the port's quantity is at its end at another time than the original's on purpose,
the entry says when: `"restsAtMs": 64`, the milliseconds after time zero at which the port
is expected to rest. The port's rest then has to be within `leadIn` frames of that time,
earlier or later, in the place of the original's rest, which the row still prints; the
begin is compared with the original's as before. Compute the number from what moves the
quantity (the spring, by the port's rule of where it rests or passes a value, on the clock
of the series) and write the derivation into the reason; never take it from a capture.
Only an entry with `timeFrame` can have it.

```json
{
  "surface.height": { "mode": "skip", "timeFrame": true, "restsAtMs": 64, "reason": "..." }
}
```

An entry may also state by how many frames the port of its part is moved against the
original after the first motions were found, in the place of the search described under
[Limits](#limits): `"shift": 1` (or `-1`, or `0`).

```json
{
  "label.x": { "mode": "normalized", "shift": 1, "reason": "..." }
}
```

It is for a part whose first motion is known to be found a frame off on one side: an
original that moves a part in whole device pixels shows the first step of a slow start
only in its second frame, so its time zero is found one frame late, and the search, which
moves the port only when that halves the mean misfit, does not always make up for it. With
`1` the port's frame after its time zero is beside the original's time zero (the port is
compared one frame later); with `-1` the port's frame before its time zero is, or, where
it has none, the original's frame after its time zero is beside the port's time zero. That
is the sign of the shift the reports print. The shift is that of the part's time zero: all
quantities of the part, its absences and its presence are compared at that pairing, and no
shift is searched for the part, so `0` keeps it where the first motions set it. A part with
a time zero of its own is moved from that; a part with the scene's time zero is moved
alone and does not count in the search for the scene's shift. Two entries of one part that
state different shifts make the file invalid; the entry needs a reason in every mode, with
the numbers that show the frame, and cannot have the mode `skip`. The report says "shift
of the candidate +1 frame, stated by the expectation label.x and not searched".

A part that the port keeps in the picture for longer than the original, on purpose, has an
entry for its presence in the place of a quantity:

```json
{
  "indicator.presence": { "mode": "longer", "untilMs": 248, "reason": "..." }
}
```

`"mode"` is one of three, each for one run of frames, bounded by `untilMs` after time zero:

| Mode | The run that is no absence |
|---|---|
| `longer` | The port keeps the part after the original's last frame with it (described below) |
| `earlier` | The port shows the part before the original's first frame with it, the original not having had it before: for a part the original draws only from a certain size on |
| `shorter` | The port is without the part before the original is, both having had it in the frame before and the port never having it again: for a part the port takes away as soon as nothing of it is seen |

A part is in a frame or not whatever of its box is compared: absences are found, and an
entry for the presence holds, also for a part whose four quantities are skipped, with
`timeFrame` or without.

What lies beyond the bound is an absence with its frame, so a part that never comes or
never goes on one side is still found, and the other direction always is. In the frames
of `shorter` nothing is compared: one side has no values there. The frames of `earlier`
are one run up to the original's first frame with the part: frames before a gap of the
port are an absence, and so are all of them when the port has the part in the first frame
of its series, before the trigger. There the port's own course is judged, as in the frames
of `longer` (below). With
`earlier` the original's first motion is the frame its part appears in, which is later
than its motion began; its time zero is therefore tried on every earlier frame too, and
the one is kept with which the courses fit best, if that is less than half the misfit of
where the part appears. Choose `untilMs` from what moves the part (the time its spring
needs to rest, and a frame or two), not from what was measured.
With `shorter`, `untilMs` bounds only the original, which is fixed: say with `fromMs` from
when on the port may be without the part (the time its spring passes its end, less a frame
or two); a port that loses the part before that is an absence. Leave `fromMs` out only
where a time frame of the part's quantities already holds its last frame.

The entry of mode `longer` covers one run of frames: those after the original's last frame
with the part,
in which the port has had the part without a break since that frame, when the original
never has the part again. They are no absence up to `untilMs` after time zero; a port that
still shows the part later is an absence from the first such frame on, so a part that
hangs is still found. In these frames the port is compared with the original held at the
values of its last frame with the part: the values themselves in mode `all`, and in every
mode but `skip` the steps, judged by the port's own course since the original has none
there: a step that differs from the port's step before it by more than the jump limit is a
jump with its frame, the step before the first of these frames being the last one both
sides have. So a part that goes on shrinking as it shrank has no jump, and one that leaps
or halts at once while the port alone has it has. The report names the frames and how
many were compared. `untilMs` and `reason` are needed in every mode.

A step like the one before it does not say where a part goes, so in the frames the port
has alone every quantity that is not skipped is also judged by the port's own course in
the frames both sides have. Under `longer` the part is leaving or settling and goes on at
most as it went: it is never behind its last value of the frames both sides have, against
the way it went there (last value less first), by more than the floor of one device pixel
("it goes back"); no step that way is larger than its last step there, with one device
pixel to spare over all these frames together ("it goes on faster than it went"); and a
quantity that rested in the frames both sides have stays within a device pixel ("it
moves"). The values are rounded to 0.01, so a difference of one device pixel of a third comes
out as 0.33 or 0.34: the limit here is 0.34, also for the steps that are summed. So a part that slows down, rests or goes on evenly passes, and
one that grows back, speeds up or drifts off deviates. A part that still moved fast when the original
lost it may go on at that pace up to the bound: no more is known of it. Under `earlier`
the part is coming: over these frames and the two after them the port does not turn back
by more than `absolute` plus the floor once it has gone one way by more than that, the
sum of its steps is not more than its range over the frames both sides have plus that
slack, and no step differs from its next one by more than `jump` of what its progress is
a share of (its way over those frames, or its range:
[Reading the report](#reading-the-report)) plus the
floor. What the part looks like when it is gone after the bound is not judged. Everything else stays an absence: a part that
goes with the original and comes back, a gap of the original in the middle of its motion,
an original that shows a part for longer.

In these frames, of `longer` and of `earlier`, the width and the height of a part are not
judged where 8 bits no longer give them. A part that fades over a tint ends at one step of
the 255 a channel has. There an antialiased edge is as strong as the middle or gone, and the
size goes by up to a device pixel at either end while the part itself keeps it: a text of
12.33 comes out as 11.66 in the last picture of its fade. Two things have to hold. The port
alone has the part in the picture; a picture both sides have is judged whatever it shows.
And the strongest pixel of the part there is not more than one step from the ground, in the
channel the measuring uses; the ground is the color nearest to the part's that lies around
it without touching it. The measuring finds that in the port's picture
(`m3series/measure.py`): it is no matter of where the picture lies in the series, there is
nothing to write into an expectation, and a track does not have it. `x`, `y` and whether the
part is there are judged in these pictures too. The pictures around one that is left out
join: the step out of it is that from the last picture that was judged, as if they followed
each other. The report names each such picture.

Every entry that is not `all` needs a reason, and the reports print it, so nothing is left
out unseen. An entry for a part or quantity that does not exist makes the file invalid: the
pair is not compared (exit code 2 for one pair, `failed` in a run of all). `tolerances`
replaces defaults for that scene and scheme and needs its reason too, since a limit that is
wide enough switches a check off: `absolute` (0.5, logical pixels), `normalized` (0.02) and
`jump` (0.05) as shares of the quantity's way (of its range where the original goes out and
comes back), `travel` (1.0) the range in logical pixels below which a quantity has no
course, and the way up to which it counts as going out and coming back, `leadIn` (2) the
number of frames the port may start later after the trigger than the original.

A checked-in track is compared with itself by the tests, without a stated shift. It may
fail that in two ways only: by the normalized check of a `normalized-clamped` quantity
whose original goes beyond its ends (an entry of that mode on a quantity without a course
fails the tests), and by the rest of a quantity with `restsAtMs`, since the original
rests at another time, which is what that entry says.

### Reading the report

`out/report.md` has one row per scene and scheme: the verdict, the numbers of deviations
and jumps, and the worst line (of a pair that passed, the quantity closest to its limit).
`out/<component>/<scene>.<scheme>/report.md` is the report of one pair:

- **Frames, lead-in and tail.** How many frames each side has, how many of them pass before
  its first motion, from which frame of each side the comparison runs, and how many frames
  of the port after the original's last one were compared with the original at rest. These
  are information; the one verdict among them is a port that starts later than the limit
  printed in that line.
- **One row per part and quantity**, with the number that is worst against its limit, the
  limit used, and the frame of both sides it was found in:
  - `absolute`: the largest difference of the two values, in logical pixels.
  - `normalized`: the largest difference of the progress. The progress of a value is how far
    it is from the first compared value, as a share of the quantity's way, from its first
    compared value to its last, on its own side: 0 at the begin, 1 at the end, and more
    than 1 where the quantity goes beyond its end. So two sides that end elsewhere still
    compare by how they get there, and what one side goes further beyond its end than the
    other is a difference at that peak and nowhere else: it is compared like every other
    value, against the same limit. That holds wherever the original's way is more than
    `travel`. A quantity whose original goes out and comes back (a way of not more than
    `travel`, a range above it) has a course too: its progress is a share of its range
    (highest minus lowest) on its own side.
    Where the original has a way, the port has to have one, the same way round: one whose
    way is not more than `travel` is "the candidate ends where it begins" (or "does not
    move"), a deviation in the modes `normalized` and `normalized-clamped`, and in mode
    `all` left to the values themselves; one that goes from the original's end to its
    begin is "the candidate runs the other way", in every mode.
- **Jumps.** The frames in which the candidate's step of progress differs from the
  original's by more than the limit, with the frame numbers of both sides and the time
  since the first motion. This is what the comparison is for: a fault of the port shows as a
  sudden jump the original does not have. One displaced frame is one jump, at that frame.
  A jump is a difference of two steps and does not say whose step it is: the row gives both
  steps into the frame of the largest difference, in logical pixels and as shares of each
  side's way (or range, as the progress), and names the side with the larger one. The
  original places on whole device pixels, so a step can be its own while the port runs smoothly; such a jump is
  reported all the same, and its numbers say that it is not the port's.
- **Parts absent on one side**, with their frames.
- **Presence**, when the expectations have an entry for one: the frames in which the port
  alone has the part, the bound, how many of these frames were compared with the
  original's last values, and the reason; or that the port does not outlast the original
  in this comparison.
- **Sizes not judged**, when there are any: for each part the frames of the port in which
  its width and height are not judged, and why (the port alone has the part, at one step of
  8 bits: [Expectations](#expectations)). `report.json` has them as `notJudged`.
- **Gesture and still.** The gesture both sides played, and that the scene is expected to
  stand still. Both sides say these in their headers, and a pair that does not agree on
  them is not compared (exit code 2 for one pair, `failed` in a run of all). Two sides
  that rest pass; a port that moves in such a scene is the deviation "the scene is
  expected to stand still ("still" in the reference's header), the candidate moves from
  frame N on", N its first frame that differs from its frame 0 by more than half a device
  pixel, with `--no-align` too.
- **Sheets.** `sheet_NNNN.png`, one per reported candidate frame: the frames from two before
  to two after it, the reported one under a bar, in three rows: the port, the original, and
  their difference (the original in grey, different pixels red). The original's row is only
  there when its pictures are (a comparison against `build/reference/` instead of the
  tracks); against a track the sheet shows the port alone.

`report.json` beside each `report.md` has every number, the two tracks included.

### Limits

- An overshoot on one side only that is smaller than the limit itself is not found: the
  0.30 of `switch/off.standard` against a limit of about half a logical pixel. A part that
  creeps on after it should rest counts like a displaced last frame: it sets the way.

- A part the port shows for longer (`longer`) is judged in the frames it has alone by its
  own course: it may not go back and may not go faster than its last step beside the
  original. One that goes on at exactly that last pace until `untilMs` is not found. For a
  size that ends near nothing that is about one logical pixel, since a size cannot go
  below none; for `snack_bar/hide.standard`, whose bar still has height when the
  original's is gone, it is about 10: a bar that slides on at its last pace passes.
  The rule hangs on that one last step, so noise of a tenth of a pixel in a capture can
  raise a false alarm; none shows in the captures so far.

- **A size at one step of 8 bits is not judged** in the pictures the port has alone
  ([Expectations](#expectations)): a part that also shrinks or grows there, at one step from
  its ground, is not found. At two steps it is, and so is every size in the pictures before.
  In a picture both sides have, the size is judged at one step too, against a limit of nearly
  a logical pixel, in which the edges that are rounded away have room. A part that is more
  than half opaque is never at one step, whatever lies beside it, and one without a tint
  counts as absent below half its opacity. Only in the one picture in which it is just half
  opaque can it be taken for one at one step, when something in the tint of its own marker
  lies within two device pixels of it without touching it. Which frame begins and ends a
  motion is found from every picture.

- **Alignment on the first motion.** The two sides need different numbers of frames between
  the trigger and the first frame of the animation. Each side's time zero is the frame
  before the first one that differs from its frame 0 by more than half a device pixel, and
  the candidate is then tried one frame earlier and later as well, since a slow start
  crosses that threshold a frame earlier on the side that travels further. The lead-ins and
  the shift are printed. The original's lead-in is its own latency after the trigger (three
  to four frames here) and nothing to reproduce: a port that starts earlier is no finding.
  A port that starts more than `leadIn` frames (2) later than the original is a deviation,
  "the candidate starts N frames (M ms) later after the trigger than the reference", and
  its motion is compared all the same. So a delay of up to the original's latency plus that
  limit does not show. `--no-align` compares frame for frame and judges no lead-in.
  In a scene with a gesture the candidate is not tried a frame earlier or later: its first
  picture is the same moment on both sides, the finger down with the lift to come, and two
  sides that start at different speeds would otherwise be set a frame apart
  (`bottom_sheet/release_down`). The lead-ins are found and judged as everywhere.
- **A part with a lead-in of its own.** One time zero per side fits a scene whose parts
  begin together. Where the original takes one part away at once and moves another only
  after it has laid itself out again (the check and the label of a segment that is no
  longer selected: two frames), the second part's latency would show as a deviation of
  its course. A part whose first motion on the original lies `leadIn` frames or more after
  the scene's, and which moves on the port too, is set on its own first motion on both
  sides, and tried a frame earlier and later by itself; it does not count in the search
  for the scene's shift. The report prints its lead-ins
  ("Lead-in of the part label, its own: ..."), its frames and times count from there, and
  it has its own late start: "the candidate's part label starts N frames (M ms) later after
  the trigger than the reference's". A part that begins less than `leadIn` frames after
  the scene keeps the scene's time zero: by that much the first motion of a slow start is
  found late anyway. Only a part that moves is set so; one that only comes or goes keeps
  the scene's time zero, and a port that takes it away or shows it at another time has an
  absence. How long after the scene the part starts, its stagger, is compared and printed
  for both sides: the original's holds its own latency, so the port's may be shorter by
  the original's lead-in and `leadIn` frames, and longer by `leadIn` frames ("the
  candidate's part label starts N frames after the scene's first motion, the reference's
  M frames: K frames earlier"). So a stagger the port has lost shows once it is longer
  than the original's lead-in and the limit (5 frames here), and not below that.
  An entry may state the shift of a part in the place of the search (`"shift"`, under
  [Expectations](#expectations)).
- **Quantisation floor.** The original places parts on whole device pixels, so its numbers
  move in steps of a third of a logical pixel. One such step is added to every limit: to
  `absolute` as it is, to `normalized` and `jump` as a share of what the progress is a share
  of: the original's way, or its range where it goes out and comes back. A quantity with a
  small way has wide limits for that reason (4 logical pixels: 0.10 instead of 0.02), and
  what happens below that step cannot be told.
- **The ends are checked, the middle is compared.** The compared frames have to reach the
  original's last moving frame: a port that starts so late or ends so early that they do
  not is a deviation, however well the few frames fit. Frames of the port after the
  original's last one are compared with the original held at its last values, which needs
  an original that rests in its last three frames; a scene that is still moving at its end
  cannot judge them and reports that: record a longer `durationMs`. Frames of the original
  after the port's last one are not compared with anything once its motion has ended.
- **`normalized` is loose on a long way.** In that mode the limits are shares of the
  way, so a displacement of one frame by several logical pixels passes where the way is
  long (2 logical pixels on a way of 100). The mode is only for quantities whose end
  values differ on purpose; everything else stays `all`, where the values themselves are
  compared.
- **A still quantity in mode `normalized`.** Where the original keeps a quantity still, the
  port may move it by up to `travel` (1 logical pixel) in that mode without a finding.
- **The same time only to within a frame.** The two sides are aligned by whole frames. When
  their first motions lie a part of a frame apart, the port is sampled a little earlier or
  later than the original throughout, which shows as a small absolute difference where the
  motion is fast.
- **A frame displaced beyond the range.** The progress of a quantity that goes out and
  comes back is a share of its range, and one frame that lies outside of where the
  quantity otherwise moves stretches the range of its side. The jump is reported at the
  right frame, but the normalized number of that quantity is then inflated over the whole
  course. A quantity that travels has that only in its first or last compared frame, which
  set its way.
- **A short way with a wide swing.** Whether the progress is a share of the way or of the
  range is decided by the original's way alone: above `travel` (1 logical pixel) it is the
  way. A quantity that swings far and ends a little more than that from where it began has
  a progress of many times 1 on its swing, so a port that ends a part of a pixel elsewhere
  differs widely there, and one whose own way is not more than `travel` has no course.
- **The velocity of a release is each side's own estimate.** The original fits a parabola
  to the moves of the last 100 ms; Qt takes 0.7 of the last move's distance over the time
  between the last two events (Qt 6.11.3, `QMutableEventPoint::setTimestamp`). A gesture
  that ends on the move hands the two springs different velocities for that reason
  (`bottom_sheet/release_down`: 2125 a second in the original, 1400 in the port, before
  both take the same share of it near the edge); one that ends at rest does not
  (`bottom_sheet/release_up`).
- **The centre needs all four sides.** A part's centre is the centre of its outline, so a
  part that another one covers in places keeps it, as a track does under its thumb. Once a
  whole side is covered or outside the picture, the centre moves, and so do width or
  height.
- **A sliver is not a size.** Where only a rounded corner's tip of a part is left in the
  picture, its width is the chord of the arc and changes by pixels with a tenth of a pixel
  of height (`reference/bottom_sheet/close.*/expectations.json`).
- **Parts thinner than a device pixel** come out about one device pixel thick, and a part
  that fades below half its opacity counts as absent.
- **A corner through a slit is good to 0.38 logical pixels**, 1.14 device pixels, in
  `button_group/*`. The height that fits the tracks is that of the arc at d = 5/6 from the end, the middle of
  the slit's last device pixel (`scenes/CornerSlit.kt` has the formula). Near its end an
  arc is steep, so the height answers a tenth of a pixel across the arc with two tenths at
  each corner, and the two renderers do not draw an arc alike to that. Against that ideal
  arc the original's height stays within -0.21 and +0.06 over the radii of these scenes.
  The port's has an offset that depends on the radius and has a step in it, which is no
  noise: -0.44 to -0.51 near a radius of 8, -0.32 to -0.42 from 7.5 to 6, a step to -0.10
  between 6.0 and 5.7, and from there a drift to -0.30 at 4. The cause, as the port's
  author states it: the container is an ordinary Rectangle of Qt Quick with radii, whose
  arc Qt draws in segments with a smoothed edge. So a radius that is wrong by less than
  about 0.25 is not seen through the slit, and the step costs about 0.043 of the way
  from 8 to 4. Measured on `button_group/connected_*`, in a container 40 high: 31.05 in
  the original and 30.67 in the port for corners of 8, 36.90 and 36.59 for 4, 11.35 on
  both sides for full ones.
  On `split_button/*`, at rest in each shape: 36.90 and 36.59 for 4, 24.69 and 24.52 for
  12 and 11.42 and 11.38 for full ones in a container 40 high; 87.05 and 86.67 for 8 and
  67.35 on both sides for 20 in one 96 high. The widest of these is 0.38, under half of
  the limit of the values themselves, 0.833.
- **What lies over a slit has to keep its opacity.** A layer the component draws over its
  container in the container's shape (the checked trailing button of a split button: its
  content color at 0.1) is in the slit too. Painted opaque in the marker color on one
  side only, it draws the antialiased edge of the shape a second time at full strength,
  a coverage of 1 - (1 - c)² in the place of c, and the slit comes out higher than the
  shape is: 11.90 in the place of 11.38 for the full corners of the port. Both sides give
  such a layer the marker color at its own opacity
  (`scenes/split_button/MarkedSplitButton.qml`, `scenes/SplitButtonScenes.kt`).
- **A way shorter than `travel` is compared by its values only.** In
  `split_button/press_trailing` and `split_button/release_mid_press` the original's icon
  goes 0.67 logical pixels, from 143.33 to 144.00, which is below the `travel` of 1: the
  icon has no course there, and only the limit of the values themselves, 0.833, holds. A
  port that did not move the icon at all would be 0.76 off at the pressed end and pass.
  The optical offset is checked in `split_button/tap_check` and `split_button/uncheck`,
  where the way is 1.67 and the course is compared.
- **A stated place is not a checked one.** The tool has no mode for an offset that is
  known: an entry of mode `normalized` on a quantity that stands still, as `first.x` and
  `indicator.x` of the still scene `button_group/overflow`, enforces nothing of the
  place. Their reasons state what was computed, 94 and 166 in the port against 90 and 162
  in the original, the row that the original moves by half of what it is too wide, and
  nothing checks those numbers; only that the quantities do not move.
- **A motion that begins with the touch-down** and is still on its way when the finger is
  lifted is not at the same place on both sides in the first picture. The original's
  animation counts its time from the first frame after the touch-down, and one that a
  state of the composition starts, as a toggle button's shape, from the frame after
  that; the port's begins with the touch-down. The comparison does not look for a shift
  in a scene with a gesture, so an entry states it where the sources give it
  (`reference/button_group/tap_short.*/expectations.json`: one frame). Where the two
  sides then turn round at different places, or where the latency comes a second time in
  the series, it cannot be stated, and the pair deviates
  (`button_group/connected_tap_select`, `button_group/connected_release_mid_press`,
  `button_group/press_again_on_the_way_back`,
  `split_button/tap_check`, `split_button/release_mid_press`, under [Open](#open)).

- **A motion without an end** (a wave that moves on, an indeterminate indicator) never
  rests, and the port begins it some pictures before the original, whose latency after
  the trigger the port does not have. The port's last pictures then lie after the
  original's last one, where they are compared with the original at rest. The original
  counts as at rest when its two pictures before the last differ from the last by not
  more than half a device pixel, 0.167 logical pixels, in every compared quantity
  (`m3series/compare.py`, `REST_FRAMES`); otherwise the pair deviates: "the reference
  does not rest at its end; record a longer duration", which no duration answers. So a
  scene whose motion goes on passes only where that holds at its end, and how safely
  differs. The linear scenes with a wave end at the wave's crest in the slit by design
  (0.04 of 0.167). `circular_wavy/determinate_050` and `circular_wavy/amplitude_up` end
  with the wave in full motion and pass because the slit happens to change by 0.14 and
  0.10 there: their verdicts are fragile, and another duration, slit or pin can turn
  them into that deviation without a fault of the port. `linear_wavy/jump_0_1` rests at
  its end in the same accidental way. The scenes that do not rest are under
  [Open](#open). Their rows are still compared and say passed or deviation each.
- **A series is 300 pictures at most**, 2328 ms of animation time at half speed and with
  the lead-in allowance. A cycle of 1750 ms is recorded once and a little more
  (`linear_wavy/indeterminate`), one of 6000 ms to less than its half
  (`circular_wavy/indeterminate`). A scene cannot begin at a later moment of a cycle:
  both sides count a cycle from where the component begins.
- **A jump before an animation.** The original reads the progress of a wavy progress
  indicator while it draws, so a new progress is in the first picture after the trigger;
  the animation of the amplitude that follows from it is launched from that drawing
  (`internal/LinearWavyProgressModifiers.kt:344`: "amplitudeAnimationJob =
  coroutineScope.launch {") and shows its first step two pictures later than the port's,
  which begins it with the change (`src/material3/wavyprogress/wavyprogressmotion.cpp`,
  `setAmplitude`: "beginAmplitude();"). That is a difference the port states,
  `docs/known-differences.md`: "A change of the amplitude begins with the change of the
  value itself, where Compose starts it from its drawing and shows its first step two
  frames later." The two sides are set on their first motion, so
  a part that jumps with the progress is set on the jump, and what is animated after it
  is compared two pictures apart. In a trial that is not checked in, a scene that
  followed the whole line from 0.05 to 0.5, the height of the line's box deviated for
  that reason alone. No entry can state a shift of one quantity, or one of two pictures,
  so the sentence is the cause named here and no expectation: `"shift"` is that of a
  whole part and is -1, 0 or 1.
  The scenes follow the amplitude through the slit alone for that reason, where the
  first motion is animated on both sides.
- **The wave and the amplitude begin a picture apart in the original.** Its last picture
  without a change is picture 2 for the amplitude and picture 3 for the wave: the
  amplitude's animation is launched from the drawing of the new progress, the wave's
  from the composition that sets its speed
  (`internal/LinearWavyProgressModifiers.kt:268-275, 295-322, 344`). The port begins
  both with the change. One time zero per part cannot take that out, so in a scene with
  both, one of them is compared one picture off. That eats a part of the margin:
  `linear_wavy/amplitude_up` passes at 0.086 of a limit of 0.140 and
  `linear_wavy/amplitude_down` at 0.073 of 0.151 (`phase.y`).
- **A slow start is found late, and not alike on both sides.** The first motion is the
  first picture that differs from picture 0 by more than half a device pixel. A height
  that begins to fall by the emphasized accelerate curve crosses that late, and the
  original, drawn by another renderer, some pictures before the port. In a trial that is
  not checked in, the height of a wave seen through a window of two wavelengths, the two
  sides were set four pictures apart for that reason, and the pair deviated. The search
  tries one picture earlier and later. The linear scenes in which the amplitude falls
  let the wave move, so that the first motion is the wave's; in
  `circular_wavy/amplitude_down`, whose wave stands, it is the jump of the first step
  ("The star and the morph").
- **What the slit of a wave tells**, tried with series that were computed and not
  captured (a model of the port's wave in the slit, and the port's own track played by
  another course; the programs are not checked in), each compared with the checked-in
  track. `linear_wavy/determinate_050`: a wave that runs the other way deviates (0.71
  against 0.076, and so does the port's own series played backwards); a speed that is
  2 percent lower passes, one that is 2 percent higher or 3 percent lower deviates; a
  wavelength of 39 to 45 with a speed equal to it passes, 38 and 46 deviate; a crest
  2.2 to 3.8 high in the place of 3 passes in the slit, 2.0 and 4.0 deviate, and the
  height of the line's box in that scene checks the crest to 0.83 on 10.
  `linear_wavy/amplitude_up`: a rise in 400 to 600 ms passes, 350 and 700 ms deviate,
  as do a rise at an even pace, a wave that stands and one that runs the other way.
  `linear_wavy/amplitude_down`: a fall in 475 ms passes, 450 and 525 ms deviate, as do
  the standard curve, an even pace, a wave that stands and one that runs the other way.
  `circular_wavy/amplitude_down`: a fall at an even pace, by the standard curve, in
  475 ms or less and in 525 ms or more deviates, as do an amplitude that never falls
  and one that is flat at once. `circular_wavy/determinate_050`: the port's own series
  played backwards deviates. Not tried: the speed and the number of waves of the
  circular indicator, and the rise of `circular_wavy/amplitude_up`.
- **The star and the morph.** A circular indicator that is made with the amplitude 1
  draws the star, and from the first step of an amplitude that changes on the morph
  between the circle and the star, at every amplitude
  (`internal/CircularWavyProgressModifiers.kt:612`: "requiresMorph =
  amplitudeAnimationJob != null"; the port,
  `src/material3/wavyprogress/wavyprogressmotion.cpp:529`: "requiresMorph =
  m_amplitudeEverRan; // CW:612"). The morph at 1 has its tips elsewhere than the star,
  so the arc jumps in a slit with that step, on both sides, which is no part of the
  animation. `circular_wavy/amplitude_down` therefore has its slit where the two shapes
  lie at nearly the same y, in the lower half, 38 from the left: there `phase.y` jumps
  by 0.32 (45.48 to 45.16) and then goes 2.42 with the amplitude (to 47.58), and
  `phase.height` jumps from 4.57 to 10.28 and falls to 6.13 with it. In the slit of the
  other circular scenes the jump was 1.41 of a way of 1.88, and a fall at an even pace
  or in 650 ms passed.
- **`across_010` and `across_095` add a place, not a course.** The slit lies in the
  first 6 logical pixels of the line, where the wave is the same whatever the progress:
  the port's series of `linear_wavy/across_010` and `linear_wavy/amplitude_up` are the
  same number for number, and so are those of `across_095` and `amplitude_down`.
  Together they say that the amplitude's thresholds lie between 0.05 and 0.15 and
  between 0.9 and 0.97. That a line is shorter than a wavelength is not seen.
- **The slit at the end never shows the stop indicator gone.** The round end of the line
  comes into the slit at 98.75 percent and the stop indicator ends at 99.17 percent,
  both in one color: `end.height` falls from 3.25 to 0.79 in the original and from 3.19
  to 0.87 in the port and rises again (`linear_wavy/stop_indicator`).
- **The box of two lines in one color is the box around both.** The two lines of the
  indeterminate linear indicator have one color on both sides. Their box shows the first
  line's head until 1000 ms, its tail from 250 to 650 ms, and the second line alone from
  1250 ms on; the first line's tail and the second line's head between 650 and 1250 ms
  lie inside it. The slit in the middle shows when each of the four ends is there.
- **The stop indicator has the line's color** on both sides (the original:
  `internal/LinearWavyProgressModifiers.kt:545`; the port: one `color`). It is followed
  through a slit at the end of the track, which shows its height there, and the upper
  indicator of the scenes has none, so that the box of its line ends where the line does.
- **The wavy progress indicators read no motion scheme**: the two tracks of each of their
  scenes are the same, number for number.
- **A popup's picture ends at the popup's box.** Robolectric draws every window into a
  picture of the size of its root view before it lays them over one another
  (`ShadowUiAutomation.java`, `takeScreenshot`: "Bitmap window = Bitmap.createBitmap(
  root.getRootView().getWidth(), root.getRootView().getHeight(),"), so what a popup draws
  beyond its layout is not in the series, as the overshoot of `menu/open*.expressive`
  ("Open"). A phone draws it: the popup sets "clipChildren = false" and an elevation of
  8 dp (`AndroidPopup.android.kt`), and Android keeps twice the elevation around such a
  window (`WindowManager.java`, `setSurfaceInsets`: "(int) Math.ceil(view.getZ() * 2)").
- **What the scenes of `menu` leave out.** Both schemes play the grouped menu
  (`DropdownMenuPopup`), since the port's theme is always the expressive one here and the
  scheme is only that of the springs; the menu with `Theme.Material3` is not compared. The
  opacity of the menu is not compared, only how long its surface is seen. The color of a
  selected entry is read at one moment, half of the way, between two colors that lie close
  together, so the known difference between sRGB and Oklab does not show
  (`MenuScenes.kt`, `notSelected`). `group_hover_leave` has a mouse on an entry on the
  original's side; the port's scene writes `wasHovered` of the group instead, since a
  series has no mouse there. So it compares the corners after the mouse has left, and not
  that the port takes a mouse on an entry for one on its group
  (`tests/auto/menu/tst_menuselection.cpp`, `groupHoveredAndLeft`, does that). With the
  standard scheme it still passes when the port is 10 percent slower. The scenes of the
  entries put their own mix of marker colors in the place of the container's color, so
  neither the port's binding of a selected entry's color nor the colors of the theme are
  tested by them, and the icon of the last entry of `item_select` and `item_deselect` is
  hidden (`MarkedEntries.qml` says why). Of an entry only the right corners are seen. The
  place of a menu above its anchor is set by the scene, and `open_submenu` moves the submenu by
  the 2 that the port has it higher than Compose's sample. Not seen either: the
  corners between groups, three groups or more, and a menu that grows wider with the icon of
  a selected entry, since these entries fit into the least width of 120.
- **The opacity of a menu item is read at two moments, not followed.** In
  `fab_menu/menu_expand_3` and `fab_menu/menu_collapse_3` an item over the strip of its
  tint is in the picture from the first step of its opacity on, and the part `column`,
  over white, from the step at which an item is half opaque: the fourth, 32 ms after
  the item began (the fast effects spring is at 0.435 after 24 ms and at 0.586 after
  32 ms). Both sides show `column` 3 pictures after the first item. What the opacity
  does between and after these two moments is not compared. What `column` enforces of
  the second, tried with the port's own track of `menu_expand_3`: a `column` built from
  the items' boxes with the moment of half opacity one picture early or late and the
  widths on time deviates, by 8.0 to 8.7 logical pixels of `column.width` against 0.833,
  and by 15.3 to 16.0 two pictures late; the whole course of `column` moved by 1 or 2
  pictures, the width with it, passes, and 3 pictures later deviates. So an opacity that
  is off against the width is found to the picture, and a menu that is late as a whole
  is not, up to 2 pictures. The other menu scenes have no such part: `column` lies over
  its tint in `menu_expand_6` and `menu_collapse_6`, and `menu_expand_start_aligned`
  and `menu_expand_rtl` have none.
- **The stagger of a menu is checked by `column`, not by the items.** The item at the
  top and the one in the middle are parts with a lead-in of their own. Moved 1 or 2
  pictures later or earlier against the item at the bottom, the port's own track of
  `fab_menu/menu_expand_3` still passes, and 3 later deviates ("the candidate's part top
  starts 7 frames after the scene's first motion, the reference's 4 frames"). The height
  of `column` steps where an item above the first comes or goes, and a step that is one
  picture early or late deviates in `menu_expand_3`, `menu_collapse_3`, `menu_expand_6`
  and `menu_collapse_6` with both schemes: by the height at that picture, 60.0 or 119.8
  to 119.9 logical pixels, or by the width at the moved pictures, 6.2 to 8.2. The
  moment of the first item is that of the scene and compared with nothing: the count's
  first 48 ms of `menu_expand_3`, 32 ms of `menu_expand_6`, are the lead-in, which is 4
  pictures longer on the original's side in every menu scene. Whether the original's
  item begins a picture or two after its count has reached it, as the port's
  documentation reads the source, is inside those 4 pictures and cannot be told from the
  original's latency after the trigger.
- **What the scenes of the toggle button and of the menu tell**, tried with the port's
  own tracks, each changed in one way and compared with the checked-in track (the
  program is not checked in). Deviating, with both schemes unless said: a series played
  backwards; the springs of the other scheme (`toggle_check_medium`,
  `toggle_uncheck_large`, `toggle_check_baseline`; `menu_expand_3`: 7.66 and 7.67
  against 0.833 in `top.width`); a course 1.1 and 1.25 times as slow and 0.9 times as
  slow (the same toggle scenes, and the widths of `menu_expand_3` and
  `menu_collapse_3`); corners that end on 26 or 24 in the place of 28
  (`toggle_check_medium` and `toggle_check_baseline`: 4.1 to 4.3 and 7.6 to 7.8 in
  `corner.height`, where the pairs as they are stand at 0.72 to 0.88); the items at the
  top and at the bottom in each other's place; six items that come or go from the other
  end (`column.y` runs the other way); a menu at the other side
  (`menu_expand_start_aligned`, `menu_expand_rtl`); a content that stands at the end of
  its item that grows (`content.x`: 24.4 and 24.6). With the expressive scheme only: a
  container that stays at the top and the end of its control while it is larger than the
  control (`toggle_uncheck_large`, `container.x`: 0.103 of its way against 0.037), and
  one that never is larger than the control (`container.width`: 3.73 against 0.833). With
  the standard scheme both pass: its spring goes 0.0015 of the way beyond the end, 0.06
  logical pixels. Passing with both schemes: the content of an item 2 pictures later.
  A pair that deviates as it is (under [Open](#open)) tells a fault only by a larger
  number or another row.
- **The corner of the toggle button through its slit.** The checked button is a circle
  of 56, at whose end the arc is steepest: the slit shows 13.56 of it by the formula of
  `scenes/CornerSlit.kt`, and that height changes by 8.0 for each logical pixel across
  the arc. Measured at rest: 12.84 in the original and 13.39 in the port, 0.55 apart
  (unchecked: 33.86 and 34.05 for the 34.19 of the baseline button, 51.01 and 51.41 for
  the 51.43 of the medium one, 52.84 and 53.39 for the 53.56 of the large one). The
  original's edge lies about a quarter of a device pixel inside the shape: its edge
  pixels fit a coverage that is squared at the radius as it is, or a plain coverage at
  a radius that is 0.25 device pixels smaller, equally well (a root mean square of
  0.061 and 0.060, measured in the review of these scenes). The first reading has a
  cause in the source, which draws the container as a rounded rectangle inside a layer
  that is clipped to the same shape (`FloatingActionButtonMenu.kt:536-547`), each
  antialiased; that this is what happens is supported by those lines and not proven. On
  the way the two sides are up to 0.92 apart, about 0.3 more than at rest, and that
  remainder is not explained. With the limit of the values themselves at 0.833, five
  pairs deviate by `corner.height` alone ([Open](#open)), and the seven others pass
  with 0.67 to 0.83 in that row: a corner has to be wrong by more than these numbers
  to be told from them.
- **The baseline toggle scenes cannot tell where the container stands in its control**:
  its container is as large as the control at both ends, 56, and never larger. The
  medium and the large ones tell the top and the end (`container.x` and `container.y`
  go 12 and 20), and their way back with the expressive scheme the middle.
- **The icon of the toggle button is a block.** What is compared is the size and the
  place the button gives its icon, not the icon, its color or its change at half of the
  way. The original's side has the block sized by `Modifier.animateIcon`, which rounds to
  whole device pixels.
- **The button of a menu is no part.** A block in a color that is no marker stands in
  its place, so that no shadow lies on a tinted strip, and where the menu puts its
  button is checked nowhere; the items' places say only that they end where a button
  of that height lets them.
- **Not seen in `fab_menu/menu_*`:** the label of an item and where an item's content is
  cut, which the port does at the item's box and the original at its round shape; an
  alignment to the middle; a menu whose items do not fit, which the original scrolls and
  the port does not, so the scenes of six items have a block of 20 in the place of the
  button, with which six items are exactly as high as the screen; the toggle button as
  the menu's button.
- **How an item fades is read in one scene, at one moment.** In `fab_menu/menu_collapse_3`
  the block of `icon` is in the first three pictures of its item's way out and gone in the
  fourth, on both sides, with its item: the original's pictures 6 to 8 and the port's 2 to
  4, and `column.height` steps in the picture after them on both sides. The port's block
  is (255, 22, 22), (255, 66, 66) and (255, 111, 111) on an item of (22, 22, 22), (66, 66,
  66) and (111, 111, 111), the colors of one picture that fades; faded by itself the block
  would be (235, 2, 2) in the first of them and still found in the fourth. The block's
  place and size are the same on both sides to 0.00 while it is there.
  `menu_collapse_3.expressive` passes and turns red on the block: one picture longer or
  shorter in the port's own track is an absence, and the pair deviates.
  `menu_collapse_3.standard` deviates as it is (the next entry), so there the same block
  is one absence more among three and turns nothing red. That is one item, on its way out;
  on a way in an item is narrower than the place of its icon while its opacity passes
  these values, so the scenes that expand tell nothing of it. These pairs also say where
  the port draws an item while it fades. With the layer on the item itself, an earlier
  state of the port, the item was up to 2 wider than it is while it faded and all twelve
  pairs of `fab_menu/menu_*` deviated (`top.width` and `column.width` 2.00 against 0.833);
  the port's layer is now that of a part inside the item
  (`src/material3/fabmenu/FloatingActionButtonMenuItem.qml`: "Qt draws the layer of an
  item as wide as the item's width rounded up to whole pixels, from a whole pixel, so an
  item whose width moves would be drawn up to two pixels too wide while it fades."), and
  the item ends at the menu's end, 224.0, in the pictures of its way out.
- **The leaving of an item with the standard scheme is checked by no pair that can turn
  red.** `fab_menu/menu_collapse_3.standard` and `fab_menu/menu_collapse_6.standard`
  deviate as they are ([Open](#open)), so the run fails with or without a new fault there.
  A regression shows only to one who reads their rows: the widths and places of
  `menu_collapse_3.standard` pass in every row, and its deviation is three absences. With
  the expressive scheme the two scenes pass, and a fault of the leaving turns them red.
- **What the scenes of the floating toolbars tell**, tried with the port's own tracks,
  each changed in one way and compared with the checked-in track (the program is not
  checked in). Deviating in every scene of `floating_toolbar/*` with both schemes: a
  series played backwards, the springs of the other scheme, and a course 1.1, 1.25 and 0.9
  times as slow. In `toolbar_expand` and `toolbar_collapse`: the horizontal contents at
  the other ends of their boxes (with the expressive scheme `horizontal_trailing.x` 11.99
  against 0.833 on the way in and `horizontal_leading.width` 16.08 on the way out) and the
  vertical ones likewise (12.09 and 16.08). In `toolbar_expand_rtl`: the contents at the
  ends that a mirrored alignment would give (12.09), and the leading content at the left
  (`horizontal_leading.x` runs the other way). With the expressive scheme only: a toolbar
  that is never longer than its contents (`toolbar_expand`, `horizontal.width` 9.30); with
  the standard scheme that passes, its spring going 0.0015 of the way beyond. In
  `toolbar_fab_*`: a button that grows about its middle (`horizontal_button.x` 7.14 to
  7.19), a toolbar that keeps its far edge (`horizontal.x` runs the other way), the
  content at the other end of the toolbar, and, with the expressive scheme only, a button
  that stays within 56 and 80 (`horizontal_button.width` or `.height` 0.094 to 0.097 of
  the way against 0.034). In `flexible_bottom_app_bar/*`: two items in each other's place,
  and an item that moves by 1 in a picture ("the scene is expected to stand still").
- **A place at rest is checked to 0.833.** `flexible_bottom_app_bar/docked_space_between`
  and `docked_fixed` are still scenes whose quantities are compared by their values. The
  original puts the items on whole device pixels, a half one beyond where the shares of
  the width fall, and the port does not round: the second of three items begins at 95.67
  in the original and at 95.5 in the port, the five items at 25.67, 69.67, 113.67, 157.67
  and 201.67 and at 25.5 and so on, 0.17 apart. An item of the port's own track that is
  0.5 further left or 1.0 further right still passes, 0.7 further left and 1.2 further
  right deviate. The five items are 12 wide, since five of 48 are wider than the screen:
  what the two sides do with items that do not fit is not compared, nor a mirrored bar,
  nor one with the insets of a window. The Qt scenes give the bar no height, so a bar that
  made itself another height than 64 would move its items in the picture, and the Qt
  scenes of `toolbar_fab_collapse`, `toolbar_fab_expand` and `toolbar_fab_collapse_rtl`
  set no place of the button, so another default than the end and the bottom would show.
- **A part with two pictures of motion can be set a picture off.** The block of an item
  beside a button at the start stands still until the toolbar is shorter than 52 and is
  then covered within two pictures. The two sides agree in these pictures picture for
  picture, three apart, as every part of the scene: the original has the block 15.67 and
  4.67 wide in its pictures 10 and 11, the port 16.0 and 4.67 in its pictures 7 and 8. The
  search for a part's own shift tries a picture earlier and later and judges by the
  progress, a share of the way over the pictures both sides have: one picture off, the two
  that are left are 0 and 1 on both sides, a fit without a misfit, so with the expressive
  scheme the search takes it, and the values are then 11.0 apart. The entries of
  `reference/floating_toolbar/toolbar_fab_collapse_start_top.expressive/expectations.json`
  state the shift 0 for `horizontal_item` and `vertical_item`, and the pair passes. What
  the pair still tells of the block, tried with the port's own track: covered within three
  pictures in the place of two, it deviates (11.33 in `horizontal_item.width`); covered as
  a whole one or two pictures later, or up to three earlier, it passes, as the first
  motion of every part with a lead-in of its own, and three later deviates. With the
  standard scheme the block has three pictures of motion and no entry.
- **Beside a button the part of a toolbar is what the button leaves of it.** The button is
  placed after the toolbar and lies over it (`FloatingToolbar.kt:1658-1675`). It is wider
  than 64, the smallest button and the gap, while the progress is below 2/3, and then
  covers the toolbar's end at its side. So `horizontal` and `vertical` of `toolbar_fab_*`
  run from the toolbar's far edge to the button's inner edge: 112 times the progress above
  2/3, 136 times the progress less 16 below it, and nothing below a progress of 0.118,
  where the part is gone on both sides. Which edge of the toolbar stands still is seen
  only above 2/3; below it the edge at the button's side is the button's. That the toolbar
  is never longer than 112 while the progress is beyond 1, and that the button is smaller
  than 56 there, is seen in `toolbar_fab_expand` and `toolbar_fab_expand_start_top` with
  the expressive scheme alone.
- **Not seen in `floating_toolbar/*`:** the colors and the vibrant ones; the shadows of a
  toolbar beside a button and of the button; the button's corners, its icon and its
  elevation under the mouse; a content of more than one item beside another; where the
  item of the content in the middle stands, which has no block; an item that is lower than
  its row; what the round shape of a toolbar cuts, which nothing reaches here; a content
  that is longer than its room; the keyboard and the focus. The moment at which a way
  begins is the lead-in, three pictures longer on the original's side in every scene, and
  is compared with nothing.

### Tests

```sh
python3 -m unittest discover -s tools/compose_reference/tests -t tools/compose_reference
```

## Open

- `button_group/connected_release_mid_press` deviates, both schemes, by the latency of
  the original alone ("Limits", "A motion that begins with the touch-down"). Both sides
  turn the shape round from rest: the original because the animation it interrupts is
  cancelled first, which leaves the velocity at 0, where its `AnimatedShapeState` is
  written to keep it (`internal/AnimatedShape.kt:84-95`; `ButtonGroupScenes.kt` has the
  lines), and the port as the running original does. But they turn at different places
  and pictures. The original's slit goes on for one picture after the lift, holds that
  height for one picture and then shrinks: 32.66, 34.07, 34.07, 33.67, 33.14 with the
  expressive scheme and 33.14, 34.5, 34.5, 34.04, 33.27 with the standard one. The
  port's is further on its way at the lift and shrinks from there at once: 35.11, 34.8,
  33.83, 32.83 and 35.25, 34.77, 33.52, 32.65.
- `button_group/press_again_on_the_way_back` deviates, both schemes, by the same latency.
  Both sides begin the renewed growth from rest, with the numbers that
  `ButtonGroupScenes.kt` computes for that reading: 64.98, 65.65, 66.65 in the original
  and 64.88, 65.74, 66.75 in the port with the expressive scheme, 64.65, 65.65, 66.65 and
  64.51, 65.69, 66.79 with the standard one. The original's way back begins two pictures
  after the lift, which the alignment on the first motion takes out, and its renewed
  growth one picture after the second press, which nothing takes out: from there on the
  port is one picture ahead (`first.width` and `second.width` 0.26 and 0.24 of the way
  apart at the port's picture 6, the original's 8).
- `button_group/connected_tap_select` deviates, both schemes: the same course to the full
  corners on both sides, the port two pictures earlier and from a shape that is further
  pressed (35.11 against 34.07 with the expressive scheme), for the reason in "Limits",
  "A motion that begins with the touch-down".
- `button_group/press_middle.expressive` is at its limit and deviates by a hair
  (`second.width`: 0.049 against 0.048). The original rounds the growth of each side to
  whole device pixels and the middle button grows by both, so its width moves in steps
  of two device pixels, where the floor of the limits is one. Its first step, 0.42 of a
  device pixel a side (the spring's 0.023 after 8 ms, of 18 device pixels), is rounded
  away, and the port's picture beside it shows 0.28 of width; the two courses are counted
  from there. With the standard scheme the first step is 0.67 of a device pixel and
  shows. The two device pixels are not stated as an expectation: the tool has no limit
  for one quantity, `tolerances` holds for every quantity of a scene and scheme, and the
  other quantities of this one move in steps of one device pixel.
- `split_button/release_mid_press` deviates, both schemes, by the same numbers: the
  shapes of a split button have one spring in both. As
  `button_group/connected_release_mid_press`, by the latency of the original alone: when
  the finger is lifted, 64 ms after it went down, the original's slit is at 32.66 (its
  shape began 32 ms before and is at 0.366 of its way), goes on for one picture to 30.01,
  stands for one, and comes back from rest (31.08, 32.66, 34.08); the port's is at 27.93
  (0.725 of its way) and comes back from rest at once (29.16, 31.24, 33.08). The icon
  passes by its values, and is reported as starting 1 picture after the scene's first
  motion where the original's starts 4 after. That is neither the touch-down nor a
  velocity: the original rounds the optical offset to whole device pixels
  (`internal/HorizontalCenterOptically.kt:85`), so its icon stands at 143.67 until its
  picture 5, while the port's, which does not round, moves from its picture 1 on (143.88,
  143.79, 143.64): the difference "no rounding to whole device pixels" of
  `docs/known-differences.md`. No entry states it.
- `split_button/tap_check` deviates, both schemes, by the same numbers: the same course
  to the full corners on both sides, the port two pictures earlier and from a shape that
  the 16 ms of the press have moved (35.22 against the original's 36.92 at rest; 1.70,
  1.57 and 1.46 apart in the port's first three pictures, 0.78 and 0.65 in the next two
  and inside the limit of 0.833 from its fourth on; both end on full corners, 11.39 and
  11.42), for the reason in "Limits", "A motion that begins with the touch-down". The
  icon passes.
- `linear_wavy/jump_0_1` deviates, both schemes, by a deliberate difference of the port,
  which no entry can state: the port goes somewhere and comes back where the original
  stays, and a mode that skipped the quantity would enforce nothing. The scene is no
  jump, which would change no amplitude: the progress runs from 0 to 1 evenly in 200 ms
  and passes 95 percent while the amplitude still grows.
  `docs/known-differences.md`: "a change of the amplitude that comes while the amplitude
  is on its way begins when that way has ended, where Compose takes it up only when its
  draw cache is next made anew (a change of the value, another function for the progress
  or the amplitude, another size, and once after an amplitude animation has begun), or
  never". The original, `internal/LinearWavyProgressModifiers.kt:339-343`: "if ( isAttached
  && currentAmplitudeAnimatable.targetValue != targetAmplitudePx &&
  (amplitudeAnimationJob == null || amplitudeAnimationJob?.isCompleted == true) )"; the
  port, `src/material3/wavyprogress/wavyprogressmotion.cpp`, `advance`: "// what changed
  on the way begins now, from what is shown". The height of the line's box goes from 4 to
  10 on both sides; the original's stays at 10, a full wave at 100 percent, and the
  port's falls again and is 4 from its picture 129 on (`line.height`: 6.0 apart there).
  The slit shows the same: the original's wave moves on at the full amplitude
  (`phase.y` from 27.01 in its picture 79 to 32.99 in its picture 142), the port's is
  the flat line from its picture 129 on (30; 2.99 apart at its picture 139). A second
  deliberate difference is in the pair, the one of `linear_wavy/phase_after_flat`: the
  port's wave stands until the progress has passed a tenth, so it is three pictures
  behind the original's, which is set off with the trigger. The line's place and width
  and the track pass.
- `linear_wavy/phase_after_flat` deviates, both schemes, by a deliberate difference of
  the port, which no entry can state: the tool has no mode for a wave that is a part of
  its length behind. `docs/known-differences.md`: "the wave of the linear one stands
  while the line is flat, so it comes back where it stood". The original starts its
  wave whatever the amplitude is (`internal/LinearWavyProgressModifiers.kt:301`: "if
  (waveSpeed > 0.dp && wavelength > 0.dp) {"); the port,
  `src/material3/wavyprogress/wavyprogressmotion.cpp`, `advance`: "const bool waveMoves =
  m_shownAmplitude > 0.0 || m_amplitudeRuns;". The wave is set off under a flat line and
  appears 248 ms later, a quarter of a turn of 1000 ms. The numbers are y, which grows
  downward on the screen. The port's wave appears on the slope it stood on, and
  `phase.y` grows from 30 to 32.11 in its picture 54, as in `amplitude_up`. The
  original's has its crest behind it by then: `phase.y` grows only to 30.24 in its
  picture 44 and falls from there (29.47 in its picture 53, 28.73 in its picture 59).
  The pair also has "the reference does not rest at its end".
- `linear_wavy/indeterminate` deviates, both schemes, by "the reference does not rest at
  its end" alone ("Limits", "A motion without an end"): every row passes, the widest at
  0.041 of its way against a limit of 0.114 (`passing.height`). A series that ends in
  the gap between two cycles, where nothing is drawn, rests, but then ends a part of a
  pixel from where it began and falls under "A short way with a wide swing".
- `circular_wavy/indeterminate` deviates, both schemes, by where the two sides are set,
  and by "the reference does not rest at its end". The indicator comes with the trigger
  and its arc is there at once, a tenth of the circle long. The original shows it in its
  picture 2, stands for a picture and moves from its picture 4 on; the port shows it in
  its picture 1, already moved. The first motion of a part that comes is the picture it
  comes in, so the port is compared two pictures early (`arc.y`: 0.643 of its way against
  a limit of 0.070). Set three pictures apart, the port's picture k beside the
  original's picture k + 3, the four numbers differ by 0.06, 0.08, 0.12 and 0.19 logical
  pixels at most over the whole series, against a limit of 0.833; that was computed by
  hand from the two tracks and is nothing the tool checks.
- `fab_menu/toggle_check_large.expressive`, `fab_menu/toggle_check_medium.expressive`,
  `fab_menu/toggle_check_medium.standard`, `fab_menu/toggle_uncheck_medium.expressive`
  and `fab_menu/toggle_uncheck_medium.standard` deviate by `corner.height` alone: 0.89,
  0.88 and 0.85 logical pixels against 0.833 (the port's pictures 36, 36 and 18), 0.033
  of the way against 0.029 (picture 27) and 0.92 against 0.833 (picture 7). Every other
  row of them passes. The seven other toggle pairs pass with 0.67 to 0.83 in that row.
  The two sides' slits are 0.55 apart at rest, by where the original's edge lies, and
  up to 0.92 on the way ("Limits", "The corner of the toggle button through its slit"):
  no fault of a corner is known, and none smaller than these numbers can be told. No
  entry states it: the cause of the offset is not proven and the remainder on the way
  is not explained.
- `fab_menu/menu_collapse_3.standard` and `fab_menu/menu_collapse_6.standard` deviate,
  by a deliberate difference of the port that no entry can state so that the pairs
  pass. `docs/components.md`: "The width and
  the opacity of an item and the progress of the button rest when their spring is nearer
  than a thousandth to its end and slower than that, as every spring of the style, where
  the origin's rest at their estimated duration for the threshold 0.01." Both sides place
  an item while its opacity is not 0 (`FloatingActionButtonMenu.kt:372`: "isVisible =
  tempAlphaAnim.value != 0f"; `src/material3/fabmenu/fabmenulayout.cpp`: "const bool
  placed = alpha != 0.0;"). The original's opacity ends after 107 ms, so each of its
  items is gone in its picture 14 after it began to go, 4.33 wide in the picture before.
  The port's opacity rests after 224 ms and is 0.0051 and 0.0033 in the two pictures
  after that one, in which the item is found over its strip, 3.0 and 2.0 wide. In
  `menu_collapse_3.standard` that is three absences on the reference, one per item
  (`top`: the port's pictures 15 and 16), and nothing else. In
  `menu_collapse_6.standard` the box of `column` loses each item two pictures later than
  the original's: `column.height` is 60.0 and `column.y` 30.0 apart in the two pictures
  after each of the first five items has gone (first at the port's pictures 15 and 16),
  with 4 jumps each, and the last item is an absence on the reference (the port's
  pictures 29 and 30). An entry `presence` of the mode `longer` was tried for
  `menu_collapse_3.standard`, with 240 ms from that rest and two frames: it takes the
  absences away and compares the port's two pictures with the original's last values, in
  the mode `all`, where a width of 2.0 is 2.33 from 4.33 and the place 1.17. With the
  expressive scheme the width passes 0 after 98 ms on both sides, before the opacities
  differ, and both pairs pass. These two pairs are red as they are, so they catch no
  new fault of the leaving with the standard scheme ("Limits").
- `fab_menu`: of the scenes that the port's documentation lists
  (`docs/components.md`, "Floating action button menu"), these are recorded, some under
  another name: `toggle_check` and `toggle_uncheck` in the three sizes are
  `toggle_check_baseline`, `_medium`, `_large` and `toggle_uncheck_baseline`, `_medium`,
  `_large`; `toggle_uncheck_large_overshoot` is what `toggle_uncheck_medium` and
  `toggle_uncheck_large` show with the expressive scheme; `menu_expand` and
  `menu_collapse` with three and with six items are `menu_expand_3`, `menu_collapse_3`,
  `menu_expand_6` and `menu_collapse_6`; `menu_expand_start` is
  `menu_expand_start_aligned`; `menu_expand_rtl` has its name. Four are not recorded.
  Each needs a second trigger, at a set time after the first, which a scene has not:
  `toggle_uncheck_mid_check` (that the progress keeps its velocity at a new end),
  `menu_collapse_mid_expand` and `menu_expand_mid_collapse` (that the count goes on from
  the whole number it shows, and that an item's width and opacity keep their velocity),
  and `menu_item_added` (that an item more is there at once). So the readings of the
  port that rest on the order in which the original cancels are not compared with the
  running original yet.
- `menu/open.expressive`, `menu/open_from_end.expressive` and
  `menu/open_two_groups.expressive` deviate by the recording alone ("Limits", "A popup's
  picture ends at the popup's box"). The scale goes beyond 1 on both sides, and the
  original's picture is cut at the menu's box: in the picture 19 of `open` its lower right
  corner is cut off straight. So its surface stays at 120 by 148 where the port's is 122.33
  wide (its picture 18, the original's 21) and 150.67 high (its picture 19). The spring's
  1.094 gives 122.26 and 150.78. In `open_two_groups` it is `second` that is cut below
  (`second.height` 102.0 against 98.17, `second.y` 202.83 against 200.96). Up to the
  port's picture 12 the numbers are the same to 0.00 in the scenes of one group and to 0.17
  in `open_two_groups`. No entry is written. The overshoot is compared in one place, the
  lower edge of the first of the two groups, which lies inside the menu's box:
  `surface.height` goes to 101.92 in the original (its pictures 20 and 21), to 102.0 in the
  port, 101.88 by the spring, and `surface.y` to 98.96 and 99.0; both rows pass. **A pass of
  `open.expressive`, `open_from_end.expressive` or `open_submenu.expressive` after a change of
  the port is a warning:** a port without the overshoot passes the first two, tried with the
  port's tracks held at their ends, and has nothing left that could deviate in the third,
  and then the two rows of `open_two_groups.expressive` are the ones to read. With the
  standard scheme, whose spring goes 0.15 percent of its way beyond, 0.03 percent of the
  scale, the three pairs pass.
- `menu/open_submenu.expressive` deviates in all four rows by the recording alone, as the scenes
  above do ("Limits", "A popup's picture ends at the popup's box"). The original's surface stays
  at 120 by 148 from its picture 16 on. The port's goes to 122.33 by 150.67, and the spring's
  1.094 gives 122.26 by 150.78. `x` and `y` deviate with them: they are the middle of the
  surface, and the scale has its fixed point at the entry, at the submenu's edge. The port has
  157.17 and 175.0 there, the spring 157.13 and 174.94. Up to the port's picture 12 the numbers
  are the same to 0.00. No entry is written. **A pass is a warning here too.** Then the rows to
  read are the two of `open_two_groups.expressive`, for the overshoot of every menu, and the
  tests `tst_submenuspring::scaledFromItsEntry`, the submenu's scale in every millisecond,
  `tst_menuspring::scaleGoesBeyondTheEnd` and the row "beside it, behind" of
  `tst_menuspring::pivot`. With the standard scheme the pair passes.
- `menu/open_two_groups.standard` passes by 0.003: `second.y` is 0.830 apart, against 0.833,
  at the port's picture 15 and the original's 18. The original's spring ends at its estimated
  duration and goes the rest of its way in one step, from 198.79 to 200.0; the port's is at
  199.17 there and goes on to its end.
- `menu/close.expressive` deviates by a fault of the port: the surface is gone at its
  picture 13, 104 ms after the trigger, where the original still shows it (its picture 16;
  its opacity is 0.012 there, green 126 of the page's 128). `src/material3/menu/Menu.qml`
  shows the surfaces while "control.motionTime > 0", and `motionTime` is the time spring's
  value kept above 0, which the expressive spring passes after 98 ms. The original has no
  such condition: its scale goes on below 0.8 and it draws until its opacity has ended
  (`Menu.kt:1884-1908`). The numbers before are the same to 0.00. With the fault mended the
  pair is expected to deviate as the next one does, whose opacity has the same spring.
- `menu/close.standard` deviates by the deliberate difference of
  `fab_menu/menu_collapse_3.standard` above: the original's opacity ends after 107 ms, the
  port's when it is nearer than a thousandth to 0. The port's surface is found in two
  pictures more (its pictures 14 and 15, opacity 0.0079 and 0.0052), 97.0 and 96.67 wide
  where the original's last is 97.33.
- `menu`: of the scenes that the port's documentation listed (`docs/components.md`,
  "Menu with Material 3 Expressive"), these are recorded:
  `menu_open`, `menu_close`, `menu_open_from_end` and `menu_open_two_groups` as `open`,
  `close`, `open_from_end` and `open_two_groups`, and
  `item_select`, `item_deselect`, `item_select_icon` and `group_hover_leave` by their
  names; `open_submenu` came later (`SubmenuScenes.kt`). `item_reselect_mid_way` (that the corners turn from rest and the icon with its
  velocity) is not: it needs a second trigger, at a set time after the first, which a scene
  has not.
- `floating_toolbar/toolbar_fab_expand.expressive` and
  `floating_toolbar/toolbar_fab_expand_start_top.expressive` deviate by a deliberate
  difference of the port that no mode states: where the progress of a toolbar beside a
  button rests. `docs/components.md`, "Floating toolbars": "A box, and the progress of a
  toolbar beside a button, rest when their spring is nearer than a thousandth to its end
  and slower than that, as every spring of the style, where the origin's rest at the
  duration it estimates: the origin's progress ends with a step of about a hundredth of
  its way (1.3 of 112 for a toolbar of three icon buttons with the expressive scheme),
  which the port does not make." The toolbar of these scenes is 112 long at its end. With
  the expressive scheme the progress goes beyond 1, where the toolbar's length is kept at
  112, and swings back below it. The original's toolbar is 110.70 in its picture 38; there
  its animation ends, and the toolbar is 112.03 from picture 39 on, a step of 1.33. The
  port's is 111.04 in its picture 35, and its spring goes on: 111.08, 111.15, 111.25 and
  so on, to 112.04 in its picture 47. The widest difference is 0.95 in `horizontal.width`
  and 0.94 or 0.95 in `vertical.height`, against 0.833, in the port's picture 36; in
  `toolbar_fab_expand` also 0.97 in `horizontal_item.x` and `vertical_item.y`, the block
  that moves with the toolbar's far edge. Every other row passes; the button, 56 there,
  differs by 0.24 at most. No entry is written. The mode `all` is the one that compares
  these values, and they differ; `skip` would compare nothing of the lengths; `normalized`
  is for a quantity whose ends differ on purpose ("Limits", "`normalized` is loose on a
  long way"), and these ends are the same, 112.03 and 112.04. Tried and not checked in:
  with the lengths in the mode `normalized` both pairs pass, a toolbar that is longer than
  112 with the progress and a button that is never smaller than 56 still deviate (5.30 in
  `horizontal.x`, 0.094 of the way in `horizontal_button.width` against 0.034), and a
  toolbar that is 100 long at its end, or 1.5 longer in one picture, passes. So the two
  pairs are red as they are: what they alone see, the toolbar within 112 and the button
  below 56 while the progress is beyond 1, is read from their rows and turns nothing red.
  With the standard scheme the pairs pass.
- `floating_toolbar`: of the scenes that the port's documentation lists
  (`docs/components.md`, "Floating toolbars"), these are recorded. `toolbar_expand` and
  `toolbar_collapse` hold the horizontal and the vertical toolbar in one scene;
  `toolbar_expand_rtl` and `toolbar_fab_collapse_rtl` the horizontal one;
  `toolbar_fab_collapse` and `toolbar_fab_expand` the horizontal toolbar with its button
  at the end and the vertical one with it at the bottom, and
  `toolbar_fab_collapse_start_top` and `toolbar_fab_expand_start_top`, which are no names
  of the list, the same two with the button at the start and at the top: a scene has seven
  marker colors at most, and the list's one name stands for four toolbars of three parts.
  Of what the list says they are to show, the two boxes are no parts: a box is seen as
  what it shows of its content's block and as the container's length. Six scenes are not
  recorded. Each needs a second trigger, at a set time after the first, which a scene has
  not: `toolbar_expand_mid_collapse`, `toolbar_collapse_mid_expand_mid_collapse`,
  `toolbar_collapse_mid_first_expand`, `toolbar_expand_mid_collapse_mid_first_expand`,
  `toolbar_content_grows_mid_expand` and `toolbar_fab_expand_mid_collapse`. They are the
  scenes of a new end on the way, and the port marks its reading of that as unconfirmed
  (`docs/components.md`: "What happens at a new end on the way follows the lines named and
  is not confirmed by the running original yet; what the origin does when a content's
  length changes on its way was not read.").
- `flexible_bottom_app_bar`: `docked_space_between` and `docked_fixed` are the two scenes
  of the port's list (`docs/components.md`, "Flexible bottom app bar"), in a component of
  their own, as the list has them under their own heading: three items and five, in a bar
  239 wide.
- `text_field/*` skip the label's width: a text's width is laid out on whole pixels by the
  original and is no measure of the label's scale (the reasons in the expectations have the
  numbers). A label that is a block of a fixed width on both sides would be; the port's
  label is a text, so the scene would need a way to give it one.
