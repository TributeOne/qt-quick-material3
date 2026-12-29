// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3Api::class)

package com.example.composereference.scenes

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.material3.rememberTopAppBarState
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.input.nestedscroll.nestedScroll
import androidx.compose.ui.unit.dp
import com.example.composereference.Gesture
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.gesture

// The container of the bar. Black, so that its mixes with white are greys.
private val container = Part("container", Color(0xFF000000))

// The fill of a bar that content goes under, and of one that it leaves: white at rest and the
// marker color under scroll. The opacity of a part is no quantity: what a bar shows is the
// moment at which its fill is nearer to the marker than to white, and two series are aligned on
// their first motion. So a second bar stands above it whose fill crosses that middle with the
// first step of the same animation, a grey of 128 on its way to black, or one of 127 on its way
// to white. Both bars are one part: its box changes when the animation begins and when the fill
// of the lower bar is half way, and the time between the two is what is compared.
//
// Nothing scrolls: the state of the bars is told that their content has, 1000 pixels, far more
// than the bar's 64 dp.
private fun colorScene(name: String, underAtFirst: Boolean, first: Pair<Color, Color>) =
    Scene(
        id = "top_app_bar/$name",
        widthDp = 240,
        heightDp = 144,
        durationMs = 400,
        parts = listOf(container),
    ) { state ->
        val barState = rememberTopAppBarState()
        Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
            for ((rest, under) in listOf(first, Color.White to container.color)) {
                TopAppBar(
                    title = {},
                    windowInsets = WindowInsets(0),
                    colors =
                        TopAppBarDefaults.topAppBarColors(
                            containerColor = rest,
                            scrolledContainerColor = under,
                        ),
                    scrollBehavior = TopAppBarDefaults.pinnedScrollBehavior(barState),
                )
            }
        }
        LaunchedEffect(state.triggered) {
            barState.contentOffset = if (state.triggered != underAtFirst) -1000f else 0f
        }
    }

// A bar that comes and goes with the scrolling (enterAlwaysScrollBehavior), 64 high, let go by
// the finger on its way.
//
// Both sides follow the finger by the way it goes on, but begin after a distance of their own
// (README.md, "A gesture"). So the finger first goes up far enough to take the whole bar away
// on both sides, whatever the distance is; from the turn on the bar is where the finger is.
// At the end the finger rests for 160 ms, told by one more point at the same place, and has no
// velocity by the rule of both sides: more than 40 ms without a movement (compose ui 1.12.0:
// PlatformVelocityTracker.kt:110-114; flutter: gestures/velocity_tracker.dart:142, 217).
//
// Where the bar goes: the original's to the closer end (AppBar.kt, settleAppBar), the port's
// on the way it was going (flutter: rendering/sliver_persistent_header.dart:623-641). Each
// scene ends its gesture beyond the half of that way, where both are the same.
private fun snapScene(name: String, gesture: Gesture) =
    Scene(
        id = "top_app_bar/$name",
        widthDp = 240,
        heightDp = 400,
        durationMs = 400,
        parts = listOf(container),
        gesture = gesture,
    ) { _ ->
        val behavior = TopAppBarDefaults.enterAlwaysScrollBehavior(rememberTopAppBarState())
        Box(
            Modifier.fillMaxSize()
                .nestedScroll(behavior.nestedScrollConnection)
                .verticalScroll(rememberScrollState())
        ) {
            Box(Modifier.fillMaxWidth().height(2000.dp))
        }
        TopAppBar(
            title = {},
            windowInsets = WindowInsets(0),
            colors =
                TopAppBarDefaults.topAppBarColors(
                    containerColor = container.color,
                    scrolledContainerColor = container.color,
                ),
            scrollBehavior = behavior,
        )
    }

// Back down by 40 of 64
private val back =
    gesture(
        Triple(0, 120, 300),
        Triple(16, 120, 280),
        Triple(32, 120, 250),
        Triple(48, 120, 210),
        Triple(64, 120, 170),
        Triple(80, 120, 186),
        Triple(96, 120, 198),
        Triple(112, 120, 206),
        Triple(128, 120, 210),
        Triple(288, 120, 210),
    )

// Back down by 80, so that the whole bar is there, and up again by 40 of 64. The way up is longer
// than in the scene above: with that one the content is scrolled by 51 when the finger lifts, less
// than the 64 of the bar, and the port's bar goes no further away than the content has gone
// (flutter: rendering/sliver_persistent_header.dart:676-680), the original's does.
private val awayAgain =
    gesture(
        Triple(0, 120, 380),
        Triple(16, 120, 350),
        Triple(32, 120, 310),
        Triple(48, 120, 250),
        Triple(64, 120, 170),
        Triple(80, 120, 200),
        Triple(96, 120, 226),
        Triple(112, 120, 243),
        Triple(128, 120, 250),
        Triple(144, 120, 234),
        Triple(160, 120, 222),
        Triple(176, 120, 214),
        Triple(192, 120, 210),
        Triple(352, 120, 210),
    )

val topAppBarScenes: List<Scene> =
    listOf(
        colorScene(
            "color_under",
            underAtFirst = false,
            first = Color(0xFF808080) to container.color,
        ),
        colorScene("color_rest", underAtFirst = true, first = Color.White to Color(0xFF7F7F7F)),
        snapScene("snap_in", back),
        snapScene("snap_out", awayAgain),
    )
