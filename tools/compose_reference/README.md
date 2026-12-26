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
| `src/test/kotlin/com/example/composereference/scenes/` | The scenes, one file per component, and `Scenes.kt`, the list of all |
| `scenes/<component>/<scene>.qml` | The Qt scenes, which `--scenes` takes: one QML file per scene for both motion schemes, its root a `Scene` with `triggered` and `markers`. The capture program of `tools/compare` plays them ([its README, "Series"](../compare/README.md#series-the-motion-of-a-scene-as-stop-motion)) |
| `compare_series.py`, `m3series/` | The comparison: measures the series of both sides and compares them (Python 3, standard library only) |
| `tests/` | The tests of the comparison, on series they draw themselves |
| `reference/<component>/<scene>.<scheme>/track.json` | The original's tracks: what was measured in its series. Checked in |
| `reference/<component>/<scene>.<scheme>/expectations.json` | The deliberate differences of that scene and scheme, where there are any |

## Versions

Compose Material 3, Compose Foundation and Compose Animation are the versions of
`cmake/SourcePin.cmake` (`MATERIAL3_PIN_COMPOSE_MATERIAL3_VERSION`,
`MATERIAL3_PIN_COMPOSE_FOUNDATION_VERSION`, `MATERIAL3_PIN_COMPOSE_ANIMATION_VERSION`).
`build.gradle.kts` reads them from that file, requires exactly them, and stops when one is
missing. Compose's test library has the version of Compose Foundation. Every series names
the versions it was made with.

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
  nothing of the motion does not pass silently.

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
    "composeAnimation": "..."
  }
}
```

- `motionScheme`: `expressive` or `standard`, the motion scheme of the theme the scene was
  played in (`MaterialExpressiveTheme(motionScheme = ...)` with `MotionScheme.expressive()`
  or `MotionScheme.standard()`).
- `stepMs`: the animation time between two pictures.
- `frames`: the number of pictures. `frame_0000.png` is the scene before the trigger; then
  one picture follows after every frame of the clock: the lead-in allowance of 8 frames and
  the scene's duration divided by `stepMs`.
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
- The test uses the first `runComposeUiTest`, which the test library marks as superseded
  by the one in its package `v2`. The facts above are measured with the first one.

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
- `durationMs` is the animation time that is recorded, a multiple of 8 ms and long enough
  for the motion to come to rest.
- A part is painted in its marker color through the component's own parameters, in every
  state alike, so that it does not blend on its way; the color is opaque, pure (`#FF00FF`,
  `#00FFFF`, ...) and used for nothing else in the scene. Everything else is the
  component's default.
- The content is laid out in the box (a `BoxScope`) and reads `state.triggered`, false at
  first.
- The trigger starts the motion after the first picture. By default it sets
  `state.triggered`. A scene may give another one, any action on the test
  (`ComposeUiTest`): a click or a drag with `performTouchInput`, for example.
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
track. `--only 'switch/*'` takes a part of the scenes. The capture program shows a window;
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
`--capture` is `not-captured` and fails the run.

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
| `skip` | Nothing |

Every entry that is not `all` needs a reason, and the reports print it, so nothing is left
out unseen. An entry for a part or quantity that does not exist makes the file invalid: the
pair is not compared (exit code 2 for one pair, `failed` in a run of all). `tolerances`
replaces defaults for that scene and scheme and needs its reason too, since a limit that is
wide enough switches a check off: `absolute` (0.5, logical pixels), `normalized` (0.02) and
`jump` (0.05) as shares of the quantity's range, `travel` (1.0) the range in logical pixels
below which a quantity has no course, `leadIn` (2) the number of frames the port may start
later after the trigger than the original.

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
    it is from the first compared value, as a share of the quantity's range (highest minus
    lowest) on its own side. So two sides that end elsewhere still compare by how they get
    there, and a quantity that goes out and comes back has a course too.
- **Jumps.** The frames in which the candidate's step of progress differs from the
  original's by more than the limit, with the frame numbers of both sides and the time
  since the first motion. This is what the comparison is for: a fault of the port shows as a
  sudden jump the original does not have. One displaced frame is one jump, at that frame.
- **Parts absent on one side**, with their frames.
- **Sheets.** `sheet_NNNN.png`, one per reported candidate frame: the frames from two before
  to two after it, the reported one under a bar, in three rows: the port, the original, and
  their difference (the original in grey, different pixels red). The original's row is only
  there when its pictures are (a comparison against `build/reference/` instead of the
  tracks); against a track the sheet shows the port alone.

`report.json` beside each `report.md` has every number, the two tracks included.

### Limits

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
- **Quantisation floor.** The original places parts on whole device pixels, so its numbers
  move in steps of a third of a logical pixel. One such step is added to every limit: to
  `absolute` as it is, to `normalized` and `jump` as a share of the original's range. A
  quantity with a small range has wide limits for that reason (4 logical pixels: 0.10
  instead of 0.02), and what happens below that step cannot be told.
- **The ends are checked, the middle is compared.** The compared frames have to reach the
  original's last moving frame: a port that starts so late or ends so early that they do
  not is a deviation, however well the few frames fit. Frames of the port after the
  original's last one are compared with the original held at its last values, which needs
  an original that rests in its last three frames; a scene that is still moving at its end
  cannot judge them and reports that: record a longer `durationMs`. Frames of the original
  after the port's last one are not compared with anything once its motion has ended.
- **`normalized` is loose on a large range.** In that mode the limits are shares of the
  range, so a displacement of one frame by several logical pixels passes where the range is
  large (2 logical pixels on a range of 100). The mode is only for quantities whose end
  values differ on purpose; everything else stays `all`, where the values themselves are
  compared.
- **A still quantity in mode `normalized`.** Where the original keeps a quantity still, the
  port may move it by up to `travel` (1 logical pixel) in that mode without a finding.
- **The same time only to within a frame.** The two sides are aligned by whole frames. When
  their first motions lie a part of a frame apart, the port is sampled a little earlier or
  later than the original throughout, which shows as a small absolute difference where the
  motion is fast.
- **A frame displaced beyond the range.** The progress is a share of the range, and one
  frame that lies outside of where the quantity otherwise moves stretches the range of its
  side. The jump is reported at the right frame, but the normalized number of that quantity
  is then inflated over the whole course.
- **The centre needs all four sides.** A part's centre is the centre of its outline, so a
  part that another one covers in places keeps it, as a track does under its thumb. Once a
  whole side is covered or outside the picture, the centre moves, and so do width or
  height.
- **A sliver is not a size.** Where only a rounded corner's tip of a part is left in the
  picture, its width is the chord of the arc and changes by pixels with a tenth of a pixel
  of height (`reference/bottom_sheet/close.*/expectations.json`).
- **Parts thinner than a device pixel** come out about one device pixel thick, and a part
  that fades below half its opacity counts as absent.

### Tests

```sh
python3 -m unittest discover -s tools/compose_reference/tests -t tools/compose_reference
```
