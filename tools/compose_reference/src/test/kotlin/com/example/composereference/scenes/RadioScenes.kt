// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.material3.RadioButton
import androidx.compose.material3.RadioButtonDefaults
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.Rect
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.Path
import androidx.compose.ui.graphics.drawscope.clipPath
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The dot in the middle of the button, in one color whether the button is selected or not.
private val dot = Part("dot", Color(0xFFFF00FF))

// What of the button is in the picture: a circle around its middle that holds the dot at
// every size and ends inside the ring, whose inner edge is 8 from the middle (a stroke of 2
// inside a circle of 20: RadioButton.kt, RadioStrokeWidth and RadioButtonTokens.IconSize).
private val shown = 7.dp

// A radio button in the middle of the box, selected or not with the trigger. The component
// draws its ring and its dot in one color, so the marker is the color of both, and the ring,
// which rests, is cut out of the picture: the button is drawn through a clip to the circle
// inside the ring. Nothing of what moves is changed by that; the dot's box is what is left.
//
// Not compared by these scenes: the color, which the marker switches off. Not covered
// either: the ring, a disabled button and the ripple.
private fun radioScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "radio/$name",
        widthDp = 80,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(dot),
    ) { state ->
        RadioButton(
            selected = selectedAtFirst != state.triggered,
            onClick = {},
            modifier =
                Modifier.align(Alignment.Center).drawWithContent {
                    val inside = Path().apply { addOval(Rect(center, shown.toPx())) }
                    clipPath(inside) { this@drawWithContent.drawContent() }
                },
            colors =
                RadioButtonDefaults.colors(selectedColor = dot.color, unselectedColor = dot.color),
        )
    }

val radioScenes =
    listOf(
        radioScene("select", selectedAtFirst = false),
        radioScene("deselect", selectedAtFirst = true),
    )
