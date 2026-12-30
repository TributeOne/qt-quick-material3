// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3Api::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.requiredWidth
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.wrapContentSize
import androidx.compose.material3.DatePicker
import androidx.compose.material3.DatePickerColors
import androidx.compose.material3.DatePickerDefaults
import androidx.compose.material3.DisplayMode
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.LocalContentColor
import androidx.compose.material3.OutlinedTextFieldDefaults
import androidx.compose.material3.rememberDatePickerState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.SceneState

// The container of the selected day: the calendar's place and how long it is seen.
private val day = Part("day", Color(0xFFFF00FF))

// The container of the text field: the field's place and how long it is seen.
private val field = Part("field", Color(0xFFFF00FF))

// A block under the picker: how high the picker is, which nothing else of it says.
private val below = Part("below", Color(0xFF00FFFF))

// The marker of `day` and `field` with 128 in the place of the 0, over which they are found
// from a low opacity on (README.md, "Writing a scene"). All of the screen has this color in
// their scenes.
private val tint = Color(0xFFFF80FF)

// 2016-01-01T00:00Z, a Friday: in the first row of its month, so that what the picker is cut
// off by on its way does not come near it while it is seen.
private const val FIRST_OF_JANUARY = 1_451_606_400_000L

// The picker is 360 wide and the screen 240 (compose material3 1.5.0,
// tokens/DatePickerModalTokens.kt:36), so a scene shows a part of it. Without a title, a headline
// and the button the picker has no header (DatePicker.kt:1392-1420, 1784-1801), which has no
// motion of its own: the calendar begins at the picker's upper edge.
private const val PICKER_WIDTH = 360
private const val DAY_X = -160
private const val BELOW_Y = -40

// Only the part that is followed has a color. A text in the tint would not do: fading over the
// tint it is drawn with 127 in the place of the 128, which counts as the part. And the label's
// own box reaches above that of the field. The arrows are white, which over the tint never has
// less than its 128: a transparent color, which is a black one, is seen with the opacity that a
// button turned off gives it (IconButtonDefaults.kt:95-106).
@Composable
private fun pickerColors(dayColor: Color, fieldColor: Color): DatePickerColors =
    DatePickerDefaults.colors(
        containerColor = Color.Transparent,
        titleContentColor = Color.Transparent,
        headlineContentColor = Color.Transparent,
        weekdayContentColor = Color.Transparent,
        subheadContentColor = Color.Transparent,
        navigationContentColor = Color.White,
        yearContentColor = Color.Transparent,
        disabledYearContentColor = Color.Transparent,
        currentYearContentColor = Color.Transparent,
        selectedYearContentColor = Color.Transparent,
        disabledSelectedYearContentColor = Color.Transparent,
        selectedYearContainerColor = Color.Transparent,
        disabledSelectedYearContainerColor = Color.Transparent,
        dayContentColor = Color.Transparent,
        disabledDayContentColor = Color.Transparent,
        selectedDayContentColor = dayColor,
        disabledSelectedDayContentColor = dayColor,
        selectedDayContainerColor = dayColor,
        disabledSelectedDayContainerColor = dayColor,
        todayContentColor = Color.Transparent,
        todayDateBorderColor = Color.Transparent,
        dividerColor = Color.Transparent,
        dateTextFieldColors =
            OutlinedTextFieldDefaults.colors(
                focusedTextColor = Color.Transparent,
                unfocusedTextColor = Color.Transparent,
                focusedContainerColor = fieldColor,
                unfocusedContainerColor = fieldColor,
                cursorColor = Color.Transparent,
                focusedBorderColor = Color.Transparent,
                unfocusedBorderColor = Color.Transparent,
                focusedLabelColor = Color.Transparent,
                unfocusedLabelColor = Color.Transparent,
                focusedPlaceholderColor = Color.Transparent,
                unfocusedPlaceholderColor = Color.Transparent,
            ),
    )

// The switch between the calendar and the field of a DatePicker (DatePicker.kt:1472-1535), by the
// property that its own button sets.
//
// Not compared by these scenes: the header, which has no motion, the colors and the sizes. Not
// covered: a switch that turns back on its way.
@Composable
private fun MarkedDatePicker(
    state: SceneState,
    toInput: Boolean,
    part: Part,
    x: Int = 0,
    y: Int = 0,
) {
    val input = DisplayMode.Input
    val picker = DisplayMode.Picker
    val date =
        rememberDatePickerState(
            initialSelectedDateMillis = FIRST_OF_JANUARY,
            yearRange = 2016..2016,
            initialDisplayMode = if (toInput) picker else input,
        )
    LaunchedEffect(state.triggered) {
        if (state.triggered) date.displayMode = if (toInput) input else picker
    }
    if (part != below) Box(Modifier.fillMaxSize().background(tint))
    Column(Modifier.wrapContentSize(Alignment.TopStart, unbounded = true).offset(x.dp, y.dp)) {
        // The arrow of the years' button takes the color from around the picker, none of the
        // picker's own (DatePicker.kt:2540-2558).
        CompositionLocalProvider(LocalContentColor provides Color.White) {
            DatePicker(
                state = date,
                colors =
                    pickerColors(
                        dayColor = if (part == day) day.color else Color.Transparent,
                        fieldColor = if (part == field) field.color else Color.Transparent,
                    ),
                title = null,
                headline = null,
                showModeToggle = false,
                focusRequester = null,
                // The list of the months is a LazyRow (DatePicker.kt:1828), which is not measured
                // without a limit to its width, and the box around the picker gives none.
                modifier = Modifier.requiredWidth(PICKER_WIDTH.dp),
            )
        }
        if (part == below)
            Box(Modifier.size(width = 240.dp, height = 24.dp).background(below.color))
    }
}

private fun partScene(name: String, part: Part, toInput: Boolean, x: Int) =
    Scene(
        id = "date_picker/$name",
        widthDp = 240,
        heightDp = 400,
        durationMs = 800,
        parts = listOf(part),
    ) { state ->
        MarkedDatePicker(state, toInput, part, x = x)
    }

private fun belowScene(name: String, toInput: Boolean) =
    Scene(
        id = "date_picker/$name",
        widthDp = 240,
        heightDp = 400,
        durationMs = 800,
        parts = listOf(below),
    ) { state ->
        MarkedDatePicker(state, toInput, below, y = BELOW_Y)
    }

val datePickerScenes: List<Scene> =
    listOf(
        partScene("to_input_day", day, toInput = true, x = DAY_X),
        partScene("to_input_field", field, toInput = true, x = 0),
        belowScene("to_input_size", toInput = true),
        partScene("to_calendar_day", day, toInput = false, x = DAY_X),
        partScene("to_calendar_field", field, toInput = false, x = 0),
        belowScene("to_calendar_size", toInput = false),
    )
