// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.interaction.FocusInteraction
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Text
import androidx.compose.material3.TextField
import androidx.compose.material3.TextFieldDefaults
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The label, in one color with and without the focus. Its text is a row of dashes: letters
// are no block of one color, a line of dashes is a bar that lies where the label lies and
// is as long as the label is wide, at every size of its letters.
private val label = Part("label", Color(0xFFFF00FF))

// The line at the bottom of the field, in one color with and without the focus: its height
// is the border's width.
private val indicator = Part("indicator", Color(0xFF00FFFF))

// Three em dashes
private const val DASHES = "\u2014\u2014\u2014"

// An empty filled text field 200 wide, its top edge 12 below the top of the box, which gets
// or loses the focus with the trigger: the label goes between its place in the field and its place at
// the top, and the line at the bottom between its two widths. The focus is the one the
// field's decoration reads, a focus interaction of its interaction source, which the scene
// emits: so the field has no cursor and no keyboard, which are not what is followed. The
// container is white, the scene's background: the line lies on its lower edge, and a part
// is measured over one background.
//
// The field hangs from its top edge and is not centred: while the label is carried below its
// resting place the original's field grows (TextFieldImpl.kt:1079, the input's height takes
// what the label's progress is below none), and the port's keeps its height. Centred, the
// original's top edge would rise by half of that, and the label's place would be measured
// from an edge that moves on one side only.
//
// Not compared by these scenes: the colors of the label and of the line, which the markers
// switch off. Not covered either: the outline of an outlined field and the gap its label
// opens in it (an outline's stroke lies inside its box, so the box does not show its
// width; the line of this field is moved by the same spring), the hint, a prefix, the
// supporting text, a field with a text, an error and a disabled field.
private fun textFieldScene(name: String, focusedAtFirst: Boolean) =
    Scene(
        id = "text_field/$name",
        widthDp = 240,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(label, indicator),
    ) { state ->
        val source = remember { MutableInteractionSource() }
        val focus = remember { FocusInteraction.Focus() }
        val focused = focusedAtFirst != state.triggered
        TextField(
            value = "",
            onValueChange = {},
            modifier = Modifier.align(Alignment.TopCenter).padding(top = 12.dp).width(200.dp),
            label = { Text(DASHES) },
            interactionSource = source,
            colors =
                TextFieldDefaults.colors(
                    focusedLabelColor = label.color,
                    unfocusedLabelColor = label.color,
                    focusedIndicatorColor = indicator.color,
                    unfocusedIndicatorColor = indicator.color,
                    focusedContainerColor = Color.White,
                    unfocusedContainerColor = Color.White,
                ),
        )
        // After the field in the composition: an interaction reaches only who already
        // listens, and the field's decoration begins to listen in an effect of its own,
        // which runs before this one.
        LaunchedEffect(focused) {
            source.emit(if (focused) focus else FocusInteraction.Unfocus(focus))
        }
    }

val textFieldScenes =
    listOf(
        textFieldScene("focus", focusedAtFirst = false),
        textFieldScene("unfocus", focusedAtFirst = true),
    )
