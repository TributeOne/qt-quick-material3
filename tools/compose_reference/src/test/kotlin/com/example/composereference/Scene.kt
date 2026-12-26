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

// One motion of one component, played with a stopped clock and written as a series of
// pictures (README.md, "Writing a scene").
class Scene(
    // "<component>/<scene>", lowercase with underscores: "switch/on".
    val id: String,
    // The size of the pictures in dp, whole numbers.
    val widthDp: Int,
    val heightDp: Int,
    // How much animation time is recorded after the lead-in frames, in milliseconds: a
    // multiple of STEP_MS, and long enough for the motion to come to rest.
    val durationMs: Int,
    val parts: List<Part>,
    // False for a scene that ends in the picture it started with. Every other series must
    // end in another picture than its first one.
    val endsChanged: Boolean = true,
    // What starts the motion, after the picture of frame 0: by default the state the
    // content reads, otherwise any action on the test, a click or a drag with
    // performTouchInput for example.
    val trigger: ComposeUiTest.(SceneState) -> Unit = { state -> state.triggered = true },
    // Laid out in a white box of exactly the scene's size.
    val content: @Composable BoxScope.(SceneState) -> Unit,
) {
    init {
        require(Regex("[a-z0-9_]+/[a-z0-9_]+").matches(id)) { "not a scene id: $id" }
        require(durationMs > 0 && durationMs % STEP_MS == 0) {
            "$id: the duration $durationMs ms is not a multiple of $STEP_MS ms"
        }
        require(parts.map { it.name }.distinct().size == parts.size) {
            "$id: two parts have the same name"
        }
        require(parts.map { it.hex }.distinct().size == parts.size) {
            "$id: two parts have the same marker color"
        }
    }

    val component: String
        get() = id.substringBefore('/')

    val name: String
        get() = id.substringAfter('/')

    // The pictures of a series: frame 0, the lead-in allowance and the duration.
    val frames: Int
        get() = 1 + LEAD_IN_FRAMES + durationMs / STEP_MS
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

// Animations run at half speed, which halves the animation time between two frames.
const val DURATION_SCALE = 2

// The animation time between two pictures.
const val STEP_MS = CLOCK_FRAME_MS / DURATION_SCALE

// After the trigger a few frames pass before the first one of the animation. They are part
// of the series, and this many frames are recorded on top of a scene's duration for them.
const val LEAD_IN_FRAMES = 8

// The screen that the scenes are played on. A scene is at most this large; one whose
// component lays itself out in the screen and not in the scene's box, as a modal sheet does
// in its own window, is exactly this large.
const val SCREEN_WIDTH_DP = 240
const val SCREEN_HEIGHT_DP = 400
