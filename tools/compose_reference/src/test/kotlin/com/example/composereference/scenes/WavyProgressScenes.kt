// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.animation.core.LinearEasing
import androidx.compose.animation.core.animate
import androidx.compose.animation.core.tween
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.offset
import androidx.compose.material3.CircularWavyProgressIndicator
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.LinearWavyProgressIndicator
import androidx.compose.material3.WavyProgressIndicatorDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.key
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.SceneState

// The scenes of the two wavy progress indicators, linear_wavy/* and circular_wavy/*
// (WavyProgressIndicator.kt, with what they draw in internal/LinearWavyProgressModifiers.kt
// and internal/CircularWavyProgressModifiers.kt, LW and CW below). They move by tweens and
// keyframes of their own and read no motion scheme, so the two series of a scene are the
// same, picture for picture.
//
// What a marker color can show of a wave. The measuring knows the box of a color
// (m3series/measure.py), which of a wavy line is its envelope: x and width are the line's
// two ends, the height is the stroke and what the wave goes up and down, the y its middle.
// A wave that moves on leaves that box as it is. So a scene shows the wave a second time,
// in a second indicator that is covered but for a slit of 1 (Modifier.columnSlit in
// CornerSlit.kt): the part `phase` is what crosses that column, and its y goes up and down
// as the wave moves through and with the wave's amplitude.
//
// A defined start. The wave is an animation without an end, and the test cancels every such
// animation that begins while its clock runs by itself (compose ui test 1.12.0,
// androidMain/androidx/compose/ui/test/ComposeUiTest.android.kt:573-580: "if
// (mainClockImpl.autoAdvance) { throw CancellationException("Infinite animations are
// disabled on tests") }"), which it does until the first picture (ScenesTest.kt). So in
// the first picture every wave stands where it began, at an offset of 0, and each scene
// says below what sets its wave off with the trigger, on the stopped clock, which runs such
// animations. The port's side begins the same way: a wave that stands at 0 until the
// trigger.
//
// What the original does later than it draws. A progress that changes is drawn in the next
// picture: the indicator reads it while drawing (LW:497, 512; CW:564, 645). What follows
// from it by an animation begins later: the amplitude's is launched from that drawing
// (LW:344-354: "amplitudeAnimationJob = coroutineScope.launch {"; CW:584-603) and the
// wave's from the node (LW:306-322, CW:359-374), and a launched animation shows its first
// step some pictures after: the amplitude's in picture 3 and the wave's in picture 4, so
// their last pictures without a change are 2 and 3. The port begins both with the change.
// The comparison sets the two sides on their first motion. So:
//
// - A part that jumps with the progress and is animated after it would be set on the jump
//   and compared two pictures apart from there on. The scenes in which an animation follows
//   a jump of the progress follow the slit alone (`phase`), and the places of the line and
//   the track before and after a jump are compared by progress_jump, in which nothing is
//   animated. One thing in the slit is not animated all the same: in
//   circular_wavy/amplitude_down the arc is drawn from another shape from the first step
//   of the amplitude on, on both sides (circularScene below).
// - A scene in which the wave and the amplitude begin together has them one picture apart
//   in the original and together in the port, so one of the two is compared one picture
//   off (README.md, "Limits", "The wave and the amplitude begin a picture apart").

// The line of an indicator, or the two lines of an indeterminate one: its box.
private val line = Part("line", Color(0xFFFF00FF))

// The arc of a circular indicator: its box.
private val arc = Part("arc", Color(0xFFFF00FF))

// The track, where a scene follows it; else it has the color `beside`.
private val track = Part("track", Color(0xFFFFFF00))

// What crosses the slit of the second indicator: the wave at one place.
private val phase = Part("phase", Color(0xFF00FFFF))

// What a slit of 1 at the end of the second linear indicator shows: the stop indicator
// while the line has not come that far, then the line's end.
private val end = Part("end", Color(0xFF00FFFF))

// What crosses a slit in the middle of the second indeterminate linear indicator: there
// while one of the two lines lies across it.
private val passing = Part("passing", Color(0xFF00FFFF))

// The color of a track that is not followed. No mix of it and white is close to a marker.
private val beside = Color(0xFF00FF00)

// Where the two linear indicators of a scene stand, from the top of a box 40 high: each is
// 240 by 10, the original's size, which is the box's width.
private const val UPPER_TOP = 5
private const val LOWER_TOP = 25

// Where the slit of `phase` begins, from the left: in a line of the progress 0.05 too, which
// is 12 long, and halfway to the first crest of a wave of the length 40 that stands at an
// offset of 0 (LW:931-957: the first half wave ends at 20, with its control point at 10).
// On a slope the course of y tells which way the wave runs: it moves towards the start, so
// the crest comes to the slit 125 ms after the wave is set off, the trough 500 ms later
// and the crest again after 1125 ms. At a crest the course would be the same forwards and
// backwards. A scene whose wave still moves at its end is recorded for 1096 ms: the
// original's wave begins three pictures after the trigger, so its last three pictures are
// 1120, 1128 and 1136 ms of the wave, around that second crest, where they differ by less
// than half a device pixel and the comparison takes the scene to rest (README.md,
// "Limits", "A motion without an end").
private const val PHASE_AT = 5

// Where the slit of `passing` begins: the middle of the indicator.
private const val PASSING_AT = 120

// How the progress of a scene goes on from the trigger.
private sealed interface Course {
    val from: Float
    val to: Float

    // To `to` at once.
    class Jump(override val from: Float, override val to: Float) : Course

    // To `to` at once, `afterMs` of animation time after the trigger.
    class Late(override val from: Float, override val to: Float, val afterMs: Int) : Course

    // To `to` evenly, in `ms` of animation time.
    class Even(override val from: Float, override val to: Float, val ms: Int) : Course
}

// The progress of a scene as the original takes it, a function. The two courses that take
// time run as animations of the scene's own, so on the clock and at the speed of the
// indicator's animations; the Qt scene has an animation of the same time in their place.
@Composable
private fun progressOf(course: Course, state: SceneState): () -> Float {
    var progress by remember { mutableFloatStateOf(course.from) }
    when (course) {
        is Course.Jump -> return { if (state.triggered) course.to else course.from }
        is Course.Late ->
            LaunchedEffect(state.triggered) {
                if (state.triggered) {
                    val wait = tween<Float>(course.afterMs, easing = LinearEasing)
                    animate(0f, 1f, animationSpec = wait) { _, _ -> }
                    progress = course.to
                }
            }
        is Course.Even ->
            LaunchedEffect(state.triggered) {
                if (state.triggered) {
                    val even = tween<Float>(course.ms, easing = LinearEasing)
                    animate(course.from, course.to, animationSpec = even) { value, _ ->
                        progress = value
                    }
                }
            }
    }
    return { progress }
}

// What the second linear indicator of a scene is covered for.
private enum class Lower(val parts: List<Part>) {
    None(emptyList()),
    Phase(listOf(phase)),
    End(listOf(end)),
}

// Linear indicators with a value, one below the other in a box of 240 by 40, with the
// progress of `course`.
//
// - `whole`: the upper one, whose line and track have marker colors. It has no stop
//   indicator (stopSize 0): the original draws that in the line's color (LW:545), so it
//   would be a part of the line's box, whose right edge would then never move.
// - `lower`: the lower one, in another marker color and covered but for a slit: at
//   PHASE_AT (`phase`), or at its end (`end`, cornerSlit), with the stop indicator of the
//   defaults.
// - `moves`: whether the wave moves from the trigger on. It stands before: waveSpeed is 0
//   until the trigger, which leaves the offset at 0 (LW:323-326), and the default from
//   then on, the wavelength; the setter starts the wave's animation (LW:268-275), on the
//   stopped clock. A scene whose wave does not move keeps the speed 0.
//
// Everything else is the original's default: the size, the strokes, the gap, the
// wavelength of 40 and the amplitude as a function of the progress, 1 between a tenth and
// 95 percent and 0 at and outside them (WavyProgressIndicator.kt:490-497).
//
// Not compared by these scenes: colors, and the shape of the wave between its crests,
// which is seen in one column only. The box of the line says where it begins and ends and
// how high the whole wave is, not where its crests are. The track's and the line's round
// ends are in their boxes. How fine the slit is, is in README.md, "Limits", "What the slit
// of a wave tells": it tells the direction, the speed to 2 or 3 percent and the time of a
// fall to 25 or 50 ms, and not a crest that is 2.2 or 3.8 high in the place of 3, a
// wavelength of 39 to 45 with a speed equal to it, or a rise in 400 to 600 ms.
// Not covered either: a right-to-left layout, other strokes, gaps,
// wavelengths and speeds than the defaults, an amplitude that an app gives, an indicator
// that is not visible, and a change between an indicator with a value and one without.
private fun linearScene(
    name: String,
    course: Course,
    durationMs: Int,
    whole: Boolean,
    lower: Lower,
    moves: Boolean = true,
) =
    Scene(
        id = "linear_wavy/$name",
        widthDp = 240,
        heightDp = 40,
        durationMs = durationMs,
        parts = (if (whole) listOf(line, track) else emptyList()) + lower.parts,
    ) { state ->
        val progress = progressOf(course, state)
        val wavelength = WavyProgressIndicatorDefaults.LinearDeterminateWavelength
        val waveSpeed = if (moves && state.triggered) wavelength else 0.dp
        if (whole) {
            LinearWavyProgressIndicator(
                progress = progress,
                modifier = Modifier.offset(y = UPPER_TOP.dp),
                color = line.color,
                trackColor = track.color,
                stopSize = 0.dp,
                waveSpeed = waveSpeed,
            )
        }
        if (lower != Lower.None) {
            val slit =
                if (lower == Lower.End) Modifier.cornerSlit(atEnd = true)
                else Modifier.columnSlit(PHASE_AT)
            LinearWavyProgressIndicator(
                progress = progress,
                modifier = Modifier.offset(y = LOWER_TOP.dp).then(slit),
                color = lower.parts.single().color,
                trackColor = beside,
                waveSpeed = waveSpeed,
            )
        }
    }

// The indeterminate linear indicator, twice: with its two lines in one marker color, and
// covered but for a slit in its middle. It is composed with the trigger, so its cycle and
// its wave begin there, on the stopped clock; before, the box is empty. The cycle is 1750 ms
// (ProgressIndicator.kt:980-1063): the head and the tail of the first line go from the
// start to the end in 1000 ms each, begun at 0 and at 250 ms, those of the second in
// 850 ms, begun at 650 and at 900 ms.
//
// The original draws both lines in one color (LW:711-717), so `line` is the box around
// both. That shows the head of the first line until it is at the end (1000 ms), its tail
// from 250 to 650 ms, when the second line begins at the start, and the second line alone
// from 1250 ms on. It does not show the first line's tail and the second line's head
// between 650 and 1250 ms, which lie inside the box. `passing` is there while a line lies
// across the middle: when it comes and goes are the times at which each of the four ends
// is there, and its y is the wave of the length 20 at that place.
//
// A series holds 300 pictures at most, 2328 ms of animation time: one cycle and the first
// 578 ms of the second, not two cycles.
//
// Not compared: colors, the track and its pieces between the lines, the amplitude (it is 1
// from the first picture on). Not covered: an amplitude or a speed that an app gives.
private val linearIndeterminate =
    Scene(
        id = "linear_wavy/indeterminate",
        widthDp = 240,
        heightDp = 40,
        durationMs = 2328,
        parts = listOf(line, passing),
    ) { state ->
        if (state.triggered) {
            LinearWavyProgressIndicator(
                modifier = Modifier.offset(y = UPPER_TOP.dp),
                color = line.color,
                trackColor = beside,
            )
            LinearWavyProgressIndicator(
                modifier = Modifier.offset(y = LOWER_TOP.dp).columnSlit(PASSING_AT),
                color = passing.color,
                trackColor = beside,
            )
        }
    }

val linearWavyScenes =
    listOf(
        // A line to the middle whose wave stands and then moves on, by one wavelength a
        // second: the slit shows it from the slope to the crest, to the trough and to the
        // crest again (PHASE_AT), which tells the direction and the speed, and the box of
        // the line its end, which swings a little as the wave runs through it, and the
        // height of the whole wave.
        linearScene(
            "determinate_050",
            Course.Jump(0.5f, 0.5f),
            durationMs = 1096,
            whole = true,
            lower = Lower.Phase,
        ),
        // The progress jumps from 0.2 to 0.6 under a wave that stands: where the line ends
        // and where the track begins, before and after. Nothing is animated.
        linearScene(
            "progress_jump",
            Course.Jump(0.2f, 0.6f),
            durationMs = 64,
            whole = true,
            lower = Lower.None,
            moves = false,
        ),
        // From 0.05 to 0.5: the flat line becomes a wave in 500 ms, by the standard curve
        // (WavyProgressIndicator.kt:501-505), while the wave begins to move. Recorded to
        // the wave's second crest in the slit, as determinate_050.
        linearScene(
            "amplitude_up",
            Course.Jump(0.05f, 0.5f),
            durationMs = 1096,
            whole = false,
            lower = Lower.Phase,
        ),
        // From 0.5 to 1: the wave becomes a flat line in 500 ms, by the emphasized
        // accelerate curve (WavyProgressIndicator.kt:508-512), while it moves.
        linearScene(
            "amplitude_down",
            Course.Jump(0.5f, 1f),
            durationMs = 600,
            whole = false,
            lower = Lower.Phase,
        ),
        // Across a tenth, from 0.05 to 0.15. The slit lies in the line's first 6, so it
        // shows what amplitude_up shows, and the port's two series are the same number for
        // number. Together the two scenes say that the amplitude's threshold lies between
        // 0.05 and 0.15, and no more.
        linearScene(
            "across_010",
            Course.Jump(0.05f, 0.15f),
            durationMs = 1096,
            whole = false,
            lower = Lower.Phase,
        ),
        // Across 95 percent, from 0.9 to 0.97. As across_010: the slit shows what
        // amplitude_down shows, the port's two series are the same number for number, and
        // the scenes together say that the threshold lies between 0.9 and 0.97.
        linearScene(
            "across_095",
            Course.Jump(0.9f, 0.97f),
            durationMs = 600,
            whole = false,
            lower = Lower.Phase,
        ),
        // No jump: a run from 0 to 1, evenly in 200 ms. A jump would change no amplitude,
        // which is 0 at both ends. The progress passes a tenth after 20 ms, where the
        // amplitude begins to grow, and 95 percent after 190 ms, while it still grows. The
        // original starts no second animation while one runs (LW:339-343: "(amplitudeAnimationJob
        // == null || amplitudeAnimationJob?.isCompleted == true)") and looks again only when
        // its draw cache is made anew, which nothing does once the progress rests: its wave
        // stays at the full amplitude at 100 percent. A deliberate difference of the port,
        // which flattens the wave when the growth has ended (README.md, "Open"). A second
        // one is in it: the port's wave stands while the line is flat, until the progress
        // has passed a tenth, and is three pictures behind the original's, which is set
        // off with the trigger.
        linearScene(
            "jump_0_1",
            Course.Even(0f, 1f, ms = 200),
            durationMs = 1200,
            whole = true,
            lower = Lower.Phase,
        ),
        // From 0.95 to 1 evenly in 400 ms, a flat line. The stop indicator is 4 wide and
        // shrinks from 97.5 percent on, where the end of the line reaches it, to nothing at
        // 99.17 percent (LW:737-752: 240 * progress + 2 is then 240). `end` is what a slit
        // of 1 at the end shows: the stop indicator's height there, which falls with its
        // size as a corner's does (CornerSlit.kt), and then the round end of the line,
        // which comes into the slit at 98.75 percent (240 * progress + 2 is then 239),
        // before the stop indicator is gone. Both have one color, so the slit never shows
        // the stop indicator gone: the height falls from 3.25 to 0.79 and rises again.
        // `track` goes at 95.83 percent, where the line and the gap leave it no room
        // (LW:1109-1114).
        linearScene(
            "stop_indicator",
            Course.Even(0.95f, 1f, ms = 400),
            durationMs = 480,
            whole = true,
            lower = Lower.End,
            moves = false,
        ),
        // The wave is set off under a flat line (0.05), and 248 ms later the progress jumps
        // to 0.5 and the wave appears. The original's wave has moved on unseen (LW:295-327
        // do not ask for an amplitude), so it appears a quarter of its length further; the
        // port's stands while the line is flat. A deliberate difference (README.md, "Open").
        linearScene(
            "phase_after_flat",
            Course.Late(0.05f, 0.5f, afterMs = 248),
            durationMs = 856,
            whole = false,
            lower = Lower.Phase,
        ),
        linearIndeterminate,
    )

// Where the two circular indicators of a scene stand in a box of 128 by 64: each is 48 by
// 48, the original's size.
private const val ARC_LEFT = 8
private const val SLIT_LEFT = 72
private const val ARC_TOP = 8

// The slit of the second circular indicator, over one half of its height, so that it
// shows the arc once.
private enum class ArcSlit(val at: Int, val top: Int) {
    // 28 from the left edge, 4 right of the middle, in the upper half: near twelve
    // o'clock, where an arc of the progress 0.05 lies too.
    Upper(at = 28, top = 0),

    // 38 from the left edge in the lower half, near half past four: where the arc is
    // drawn at nearly the same y from the star and from the morph at the amplitude 1
    // (circular_wavy/amplitude_down).
    Lower(at = 38, top = 24),
}

private const val ARC_SLIT_ROWS = 24

// Circular indicators with a value, side by side in a box of 128 by 64, whose progress
// jumps from `from` to `to` with the trigger.
//
// - `whole`: the left one, whose arc and track have marker colors.
// - `slit`: the right one, in another marker color and covered but for the slit: `phase`
//   is the arc where it crosses that column, and its y says how far from the middle of the
//   circle the wave is there.
// - `moves`: whether the wave moves. With true the speed is the default, the wavelength.
//   In a scene whose progress stays, the indicators are then made anew with the trigger
//   (key), so the wave's animation, which the test cancelled, begins again with their
//   first drawing (CW:626-631), on the stopped clock. In a scene whose progress goes from
//   a flat line to a wave, the original begins the wave by itself when the amplitude rises
//   (the same lines). With false the speed is 0 and the wave stands: the original would
//   not begin a cancelled wave again while its amplitude falls to 0 (CW:626-631 ask for a
//   target above 0), so a wave that moves while it flattens cannot be played here.
//
// The star and the morph. An indicator that is made with the amplitude 1 draws the star;
// from the first step of an amplitude that changes on, it draws the morph between the
// circle and the star, at every amplitude (CW:612: "requiresMorph = amplitudeAnimationJob
// != null"; the port, src/material3/wavyprogress/wavyprogressmotion.cpp:529:
// "requiresMorph = m_amplitudeEverRan; // CW:612"). The morph at 1 has its tips at other
// places than the star, so in amplitude_down the arc jumps in the slit with the first
// step, on both sides, and that jump is no part of the animation. In the upper slit it was
// 1.41 of a way of 1.88, which left the fall almost unchecked; in the lower one the y
// jumps by 0.32 (45.48 to 45.16) and then goes 2.42 with the amplitude (to 47.58), and the
// height jumps from 4.57 to 10.28 and falls to 6.13. amplitude_up has no such jump: it
// begins as a circle and stays the morph.
//
// Everything else is the original's default: the size, the strokes, the gap, the
// wavelength of 15, which is nine waves round the circle, and the amplitude as a function
// of the progress.
//
// Not compared by these scenes: colors, and the shape of the wave, which is seen in one
// column only. The box of an arc changes little with the wave: its sides are where the
// tips of the star are furthest out. How fine the slit is: the direction of the wave is
// told (determinate_050); of the fall in amplitude_down the curve and the time, to 25 ms
// (README.md, "Limits", "What the slit of a wave tells"); how exactly the slit tells the
// speed, the number of waves and the rise of amplitude_up was not tried.
// Not covered: other strokes, gaps, wavelengths and
// speeds than the defaults, an amplitude that an app gives, an indicator that is not
// visible, a wave that moves while it flattens, and a change between an indicator with a
// value and one without.
private fun circularScene(
    name: String,
    from: Float,
    to: Float,
    durationMs: Int,
    whole: Boolean,
    slit: ArcSlit?,
    moves: Boolean,
) =
    Scene(
        id = "circular_wavy/$name",
        widthDp = 128,
        heightDp = 64,
        durationMs = durationMs,
        parts =
            (if (whole) listOf(arc, track) else emptyList()) +
                (if (slit != null) listOf(phase) else emptyList()),
    ) { state ->
        val progress = { if (state.triggered) to else from }
        val waveSpeed = if (moves) WavyProgressIndicatorDefaults.CircularWavelength else 0.dp
        val indicators =
            @Composable {
                if (whole) {
                    CircularWavyProgressIndicator(
                        progress = progress,
                        modifier = Modifier.offset(ARC_LEFT.dp, ARC_TOP.dp),
                        color = arc.color,
                        trackColor = track.color,
                        waveSpeed = waveSpeed,
                    )
                }
                if (slit != null) {
                    CircularWavyProgressIndicator(
                        progress = progress,
                        modifier =
                            Modifier.offset(SLIT_LEFT.dp, ARC_TOP.dp)
                                .columnSlit(slit.at, top = slit.top, rows = ARC_SLIT_ROWS),
                        color = phase.color,
                        trackColor = beside,
                        waveSpeed = waveSpeed,
                    )
                }
            }
        if (moves && from == to) key(state.triggered) { indicators() } else indicators()
    }

// The indeterminate circular indicator, whose arc has a marker color. It is composed with
// the trigger, so its cycle and its wave begin there, on the stopped clock; before, the box
// is empty. The cycle is 6000 ms (ProgressIndicator.kt:930-977, 1068-1076): the arc grows
// from a tenth of the circle to 87 percent in 3000 ms and shrinks again in 3000 ms, and the
// picture turns three times in the cycle and a quarter turn more every 1500 ms, each in
// 300 ms.
//
// `arc` is the box around the arc, which turns: its place and its size change with where
// the arc is and how long it is, together. A series holds 300 pictures at most, 2328 ms of
// animation time: the first quarter turn (0 to 300 ms), the second (1500 to 1800 ms) and
// the arc from a tenth to 0.7 of the circle. The cycle's second half, in which the arc
// shrinks, and the third and fourth quarter turns are not recorded.
//
// Not compared: colors, the track, the wave's motion round the arc, which the box hardly
// shows. Not covered: an amplitude or a speed that an app gives.
private val circularIndeterminate =
    Scene(
        id = "circular_wavy/indeterminate",
        widthDp = 128,
        heightDp = 64,
        durationMs = 2328,
        parts = listOf(arc),
    ) { state ->
        if (state.triggered) {
            Box(Modifier.offset(ARC_LEFT.dp, ARC_TOP.dp)) {
                CircularWavyProgressIndicator(color = arc.color, trackColor = beside)
            }
        }
    }

val circularWavyScenes =
    listOf(
        // An arc round half the circle whose wave stands and then moves on for a second,
        // in which it moves by one wavelength, a ninth of the circle. The wave still moves
        // at the end, and the pair passes only because the slit changes by less than half
        // a device pixel in the last three pictures (0.14 of 0.167 logical pixels).
        circularScene("determinate_050", 0.5f, 0.5f, 1000, true, ArcSlit.Upper, moves = true),
        // The progress jumps from 0.2 to 0.6 under a wave that stands: where the arc ends
        // and where the track begins and ends, before and after. Nothing is animated.
        circularScene("progress_jump", 0.2f, 0.6f, 64, true, slit = null, moves = false),
        // From 0.05 to 0.5: the part of a circle becomes a wave in 500 ms, by the standard
        // curve, through the morph between the circle and the star, while the wave begins
        // to move. A documented difference of the port lies inside this pair and does not
        // make it deviate: docs/known-differences.md: "The wave of Compose's circular
        // indicator with a value begins to move a frame or two after its amplitude rises
        // (`internal/CircularWavyProgressModifiers.kt:346, 559, 626-631`); here it moves
        // from the first step." The wave still moves at the end, as in determinate_050
        // (0.10 of 0.167).
        circularScene("amplitude_up", 0.05f, 0.5f, 600, false, ArcSlit.Upper, moves = true),
        // From 0.5 to 1: the wave, which stands, becomes a circle in 500 ms, by the
        // emphasized accelerate curve, seen in the lower slit (ArcSlit.Lower, and "The star
        // and the morph" above for the jump of the first step).
        circularScene("amplitude_down", 0.5f, 1f, 600, false, ArcSlit.Lower, moves = false),
        circularIndeterminate,
    )
