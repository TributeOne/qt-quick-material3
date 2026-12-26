// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.material3.Checkbox
import androidx.compose.material3.CheckboxDefaults
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.example.composereference.Part
import com.example.composereference.Scene

// The check mark, in one color whether the box is checked or not: the stroke that is drawn
// when the box is checked, and that stays for a moment when it is unchecked.
private val mark = Part("mark", Color(0xFFFF00FF))

// The fill and the border of the box, in the color of the scene's background in both
// values. Their own colors go between none and the primary color under the mark, through
// greys that are as close to the marker as they are far from it, and a mark cannot be
// measured over a background that changes.
private val box = Color.White

// A check box in the middle of the box, checked or not with the trigger. The mark has its
// marker color in both values, so it does not fade: checked, its box grows as the stroke is
// drawn; unchecked, the whole mark stays for the time it is held and is gone then.
//
// Not compared by these scenes: the colors. The mark's own fade is switched off by the
// marker, and the fill and the border of the box are not shown. Not covered either: the
// dash of a box that is partly checked and the way between the check and the dash, a
// disabled box, and the ripple.
private fun checkboxScene(name: String, checkedAtFirst: Boolean) =
    Scene(
        id = "checkbox/$name",
        widthDp = 80,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(mark),
    ) { state ->
        Checkbox(
            checked = checkedAtFirst != state.triggered,
            onCheckedChange = {},
            modifier = Modifier.align(Alignment.Center),
            colors =
                CheckboxDefaults.colors(
                    checkedCheckmarkColor = mark.color,
                    uncheckedCheckmarkColor = mark.color,
                    checkedBoxColor = box,
                    uncheckedBoxColor = box,
                    checkedBorderColor = box,
                    uncheckedBorderColor = box,
                ),
        )
    }

val checkboxScenes =
    listOf(
        checkboxScene("check", checkedAtFirst = false),
        checkboxScene("uncheck", checkedAtFirst = true),
    )
