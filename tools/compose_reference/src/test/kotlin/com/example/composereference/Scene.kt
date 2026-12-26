// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference

import androidx.compose.foundation.layout.BoxScope
import androidx.compose.material3.MotionScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.toArgb
import androidx.compose.ui.test.ComposeUiTest

// What a scene's content reads: false until the scene is triggered.
class SceneState {
    var triggered by mutableStateOf(false)
}

// A part of a scene that is followed through the pictures. The scene paints it in a pure
// marker color that nothing else in the scene has, in every state alike, so that it never
// blends on its way.
class Part(val name: String, val color: Color) {
    init {
        require(color.alpha == 1f) { "the marker color of the part $name is not opaque" }
    }

    // "#RRGGBB", as series.json names it.
    val hex: String
        get() = "#%06X".format(color.toArgb() and 0xFFFFFF)
}

// One finger's way over the scene: where it is at which time. Times are milliseconds of the
// gesture's own, real time from the touch-down on, whole frames of the clock apart, so that
// every point is one event of one frame; positions are logical pixels of the scene. The
// first point is the touch-down, the last one where the finger is lifted. Both sides play
// these points: the series' header carries them to the Qt side (README.md, "A gesture").
class Gesture(val points: List<Point>) {
    class Point(val timeMs: Int, val x: Int, val y: Int)

    init {
        require(points.size >= 2) { "a gesture needs a touch-down and a point to lift at" }
        require(points.first().timeMs == 0) { "a gesture's first point is at 0 ms" }
        points.zipWithNext { earlier, later ->
            require(later.timeMs > earlier.timeMs) { "a gesture's times do not go on" }
        }
        require(points.all { it.timeMs % CLOCK_FRAME_MS == 0 }) {
            "a gesture's times are not whole frames of $CLOCK_FRAME_MS ms"
        }
    }

    // [[tMs, x, y], ...], as series.json writes the points.
    val json: String
        get() = points.joinToString(", ", "[", "]") { "[${it.timeMs}, ${it.x}, ${it.y}]" }
}

// A gesture from its points, each (tMs, x, y).
fun gesture(vararg points: Triple<Int, Int, Int>) =
    Gesture(points.map { Gesture.Point(it.first, it.second, it.third) })

// One motion of one component, played with a stopped clock and written as a series of
// pictures (README.md, "Writing a scene").
class Scene(
    // "<component>/<scene>", lowercase with underscores: "switch/on".
    val id: String,
    // The size of the pictures in dp, whole numbers.
    val widthDp: Int,
    val heightDp: Int,
    // How much animation time is recorded after the lead-in frames, in milliseconds: a
    // multiple of the scene's step (stepMs), and long enough for the motion to come to rest.
    val durationMs: Int,
    val parts: List<Part>,
    // False for a scene that ends in the picture it started with. Every other series must
    // end in another picture than its first one.
    val endsChanged: Boolean = true,
    // What starts the motion, after the picture of frame 0: by default the state the
    // content reads, otherwise any action on the test, a click with performTouchInput for
    // example. A scene with a gesture has none: its trigger is the lift of the finger.
    val trigger: (ComposeUiTest.(SceneState) -> Unit)? = null,
    // A finger that is put down and moved through these points before the picture of
    // frame 0, which shows it still down at the last one. Lifting it there is the trigger.
    val gesture: Gesture? = null,
    // True for a scene that is expected to stand still: nothing has to move after its
    // trigger, and its series is not failed for that. What moves all the same is in the
    // pictures, for the comparison to show.
    val still: Boolean = false,
    // Laid out in a white box of exactly the scene's size.
    val content: @Composable BoxScope.(SceneState) -> Unit,
) {
    init {
        require(Regex("[a-z0-9_]+/[a-z0-9_]+").matches(id)) { "not a scene id: $id" }
        require(durationMs > 0 && durationMs % stepMs == 0) {
            "$id: the duration $durationMs ms is not a multiple of $stepMs ms"
        }
        require(parts.map { it.name }.distinct().size == parts.size) {
            "$id: two parts have the same name"
        }
        require(parts.map { it.hex }.distinct().size == parts.size) {
            "$id: two parts have the same marker color"
        }
        require(gesture == null || trigger == null) {
            "$id: a scene with a gesture is triggered by the lift of the finger"
        }
        gesture?.points?.forEach {
            require(it.x in 0 until widthDp && it.y in 0 until heightDp) {
                "$id: the gesture's point (${it.x}, ${it.y}) is outside the scene"
            }
        }
    }

    val component: String
        get() = id.substringBefore('/')

    val name: String
        get() = id.substringAfter('/')

    // How much slower than they are the scene's animations are played. A scene with a
    // gesture is played at full speed: what settles a thing that a finger lets go runs at
    // full speed whatever the scale is (compose foundation 1.12.0,
    // gestures/snapping/SnapFlingBehavior.kt, fling: withContext(motionScaleDuration), which
    // is DefaultScrollMotionDurationScale, 1), and everything else in the scene is to run
    // on the same clock.
    val durationScale: Int
        get() = if (gesture != null) 1 else DURATION_SCALE

    // The animation time between two pictures: 8 ms at half speed, 16 ms at full speed.
    val stepMs: Int
        get() = CLOCK_FRAME_MS / durationScale

    // The pictures of a series: frame 0, the lead-in allowance and the duration.
    val frames: Int
        get() = 1 + LEAD_IN_FRAMES + durationMs / stepMs
}

// The motion schemes of Compose Material 3. Every scene is played once with each.
enum class Scheme(val id: String) {
    Expressive("expressive"),
    Standard("standard");

    fun motionScheme(): MotionScheme =
        when (this) {
            Expressive -> MotionScheme.expressive()
            Standard -> MotionScheme.standard()
        }
}

// The test clock of Compose steps in frames of this length and cannot be told another one
// (README.md, "The clock").
const val CLOCK_FRAME_MS = 16

// Animations run at half speed, which halves the animation time between two frames; not
// those of a scene with a gesture (Scene.durationScale).
const val DURATION_SCALE = 2

// The animation time between two pictures at half speed.
const val STEP_MS = CLOCK_FRAME_MS / DURATION_SCALE

// After the trigger a few frames pass before the first one of the animation. They are part
// of the series, and this many frames are recorded on top of a scene's duration for them.
const val LEAD_IN_FRAMES = 8

// The screen that the scenes are played on. A scene is at most this large; one whose
// component lays itself out in the screen and not in the scene's box, as a modal sheet does
// in its own window, is exactly this large.
const val SCREEN_WIDTH_DP = 240
const val SCREEN_HEIGHT_DP = 400
