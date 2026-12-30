// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3Api::class, ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.wrapContentSize
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.material3.TimePicker
import androidx.compose.material3.TimePickerColors
import androidx.compose.material3.TimePickerDefaults
import androidx.compose.material3.TimePickerLayoutType
import androidx.compose.material3.TimePickerSelectionMode
import androidx.compose.material3.TimePickerState
import androidx.compose.material3.rememberTimePickerState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.unit.dp
import com.example.composereference.Gesture
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.SceneState
import com.example.composereference.gesture

// The selector of the dial: its circle, the hand and the dot in the middle.
private val selector = Part("selector", Color(0xFFFF00FF))

// The number at 3 o'clock, as much of it as a slit shows.
private val number = Part("number", Color(0xFF00FFFF))

// AM or PM, as much of its container as a slit at its left edge shows (CornerSlit.kt).
private val corner = Part("corner", Color(0xFFFF00FF))

// What is no part: no mix of it and white is close to a marker.
private val beside = Color(0xFF00FF00)

// The marker of `number` with 128 in the place of each 0, over which it is found from a low
// opacity on (README.md, "Writing a scene").
private val numberTint = Color(0xFF80FFFF)

private const val ROOM = "room"

// The picker with the shapes of the vibrant form is 288 wide: two fields of 100 with 16 between
// them, 16, and AM and PM with 56 (compose material3 1.5.0, TimePicker.kt:1454-1478). Its dial of
// 256 begins 16 from its left edge and 132 below its upper one: 120 and a gap of 12. The scene is
// 240 wide, so it shows a part of the picker, which the places say.
//
// Not compared by these scenes: the colors, the sizes, the fields and the ripple, which is off.
// Not covered: a tap on an hour, which switches 100 ms after the selector has come to rest and not at
// once as the port does; the inner ring of 24 hours; the landscape form.
@Composable
private fun MarkedPicker(
    state: SceneState,
    x: Int,
    y: Int,
    colors: TimePickerColors,
    slit: Modifier = Modifier,
    hour: Int = 1,
    minute: Int = 15,
    minutesFirst: Boolean = false,
    then: ((TimePickerState) -> Unit)? = null,
) {
    val time = rememberTimePickerState(initialHour = hour, initialMinute = minute, is24Hour = false)
    remember(time) {
        if (minutesFirst) time.selection = TimePickerSelectionMode.Minute
        time
    }
    if (then != null) LaunchedEffect(state.triggered) { if (state.triggered) then(time) }
    CompositionLocalProvider(LocalRippleConfiguration provides null) {
        Box(Modifier.fillMaxSize().testTag(ROOM)) {
            TimePicker(
                state = time,
                shapes = TimePickerDefaults.shapes(),
                modifier =
                    Modifier.wrapContentSize(Alignment.TopStart, unbounded = true)
                        .offset(x.dp, y.dp)
                        .then(slit),
                colors = colors,
                layoutType = TimePickerLayoutType.Vertical,
            )
        }
    }
}

@Composable
private fun selectorColors() =
    TimePickerDefaults.vibrantColors(
        clockDialColor = Color.White,
        clockDialSelectedContentColor = selector.color,
        clockDialContentColor = beside,
        selectorColor = selector.color,
    )

@Composable
private fun numberColors() =
    TimePickerDefaults.vibrantColors(
        clockDialColor = numberTint,
        clockDialSelectedContentColor = numberTint,
        clockDialContentColor = number.color,
        selectorColor = numberTint,
    )

@Composable
private fun periodColors() =
    TimePickerDefaults.vibrantColors(
        periodSelectorSelectedContainerColor = corner.color,
        periodSelectorContainerColor = corner.color,
        periodSelectorSelectedContentColor = corner.color,
        periodSelectorContentColor = corner.color,
    )

private fun selectorScene(
    name: String,
    hour: Int,
    minute: Int,
    gesture: Gesture? = null,
    minutesFirst: Boolean = false,
) =
    Scene(
        id = "time_picker/$name",
        widthDp = 240,
        heightDp = 272,
        durationMs = 1200,
        parts = listOf(selector),
        gesture = gesture,
    ) { state ->
        // the dial at (-20, 8), so its middle at (108, 136)
        MarkedPicker(
            state,
            x = -36,
            y = -124,
            colors = selectorColors(),
            hour = hour,
            minute = minute,
            minutesFirst = minutesFirst,
            then =
                if (gesture == null) {
                    { it.selection = TimePickerSelectionMode.Minute }
                } else {
                    null
                },
        )
    }

// 9 o'clock and 45 minutes are at the same place, so the selector rests. The slit goes through
// the 5 of the 15, which stands at 3 o'clock around x = 229 of the dial, and beside the 3, which
// is narrower: in one of the two forms there is nothing in it.
private fun numberScene(name: String, minutesFirst: Boolean) =
    Scene(
        id = "time_picker/$name",
        widthDp = 240,
        heightDp = 272,
        durationMs = 800,
        parts = listOf(number),
    ) { state ->
        MarkedPicker(
            state,
            x = -60,
            y = -124,
            colors = numberColors(),
            slit = Modifier.columnSlit(at = 250, top = 248, rows = 24),
            hour = 9,
            minute = 45,
            minutesFirst = minutesFirst,
            then = {
                it.selection =
                    if (minutesFirst) TimePickerSelectionMode.Hour
                    else TimePickerSelectionMode.Minute
            },
        )
    }

// AM is at (172, 8) of the scene and PM at (172, 72), each 56 x 56.
private fun periodScene(
    name: String,
    pm: Boolean,
    trigger: (ComposeUiTest.(SceneState) -> Unit)? = null,
) =
    Scene(
        id = "time_picker/$name",
        widthDp = 240,
        heightDp = 136,
        durationMs = 800,
        parts = listOf(corner),
        trigger = trigger,
    ) { state ->
        MarkedPicker(
            state,
            x = -60,
            y = 8,
            colors = periodColors(),
            slit = Modifier.columnSlit(at = 232, top = if (pm) 64 else 0, rows = 56),
            hour = 7,
            then = if (trigger == null) ({ it.hour = 19 }) else null,
        )
    }

val timePickerScenes =
    listOf(
        // The minute is chosen above the dial: from 30 degrees to 150.
        selectorScene("hour_to_minute", hour = 1, minute = 25),
        // From 330 to 60 degrees, the shorter way over 12 o'clock.
        selectorScene("shortest_way", hour = 11, minute = 10),
        // Dragged off the numbers to 36.87 degrees, and let go: on to the 15 minutes at 90. The
        // first move goes the way the finger is then seen from the middle, (3, -4), and so does
        // what a side loses of it before a drag begins, which is not the same on both sides
        // (README.md, "A gesture"): the angle does not know it. 1 o'clock is the hour by both.
        selectorScene(
            "drag_release",
            hour = 12,
            minute = 15,
            gesture =
                gesture(Triple(0, 108, 36), Triple(16, 120, 20), Triple(32, 150, 37), Triple(48, 168, 56)),
        ),
        // Tapped at the 20 minutes, from 30 degrees to 120.
        selectorScene(
            "tap_minute",
            hour = 1,
            minute = 5,
            gesture = gesture(Triple(0, 195, 186), Triple(32, 195, 186)),
            minutesFirst = true,
        ),
        numberScene("numbers_in", minutesFirst = false),
        numberScene("numbers_out", minutesFirst = true),
        // From a circle to 12.
        periodScene("period_select", pm = true),
        // From 12 to a circle.
        periodScene("period_deselect", pm = false),
        // PM is pressed and held: from a circle to 12.
        periodScene("period_pressed", pm = true) {
            onNodeWithTag(ROOM).performTouchInput { down(Offset(200.dp.toPx(), 100.dp.toPx())) }
        },
    )
