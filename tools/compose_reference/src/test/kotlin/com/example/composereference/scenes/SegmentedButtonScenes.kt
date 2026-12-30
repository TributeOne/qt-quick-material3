// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.wrapContentSize
import androidx.compose.material3.SegmentedButton
import androidx.compose.material3.SegmentedButtonDefaults
import androidx.compose.material3.SingleChoiceSegmentedButtonRow
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The box of the check of the first segment: a square of the icon's size in the place of
// the check mark, which is no block of one color.
private val check = Part("check", Color(0xFFFF00FF))

// The box of the label of the first segment: a block in the place of a text.
private val label = Part("label", Color(0xFF00FFFF))

// The containers and the borders of the segments, in one color whether a segment is
// selected or not. The check fades in while it grows, and a marker that fades over a color
// far from it is only found from half its opacity on. Over this color, which is just
// farther than a half from the check's marker (128 of 255 in green, the body of a part
// ends at 127), the check is found from an opacity of 1/128 on, and the measuring takes
// the background's closeness out again (m3series/measure.py, steps 1 and 3;
// NavigationBarScenes.kt). The borders have it too: a line of the outline color over it is
// close enough to the marker to be taken for the check.
private val container = Color(0xFFFF80FF)

// A row of two segments, 200 wide, in the middle of the box, whose first segment is
// selected or not with the trigger: its check comes or goes, and its label moves aside or
// back. The check is a square of the icon's size and the label a block of 34.5 by 20, the
// size of the port's label in Roboto, since neither a check mark nor a text is a block of one
// color; the second segment has no label. The row has a width of its own, so that a check
// changes the width of no segment: the port's button without one grows at once when a check
// comes, which is no motion to compare.
//
// Not compared by these scenes: the opacity of the check and the colors of the segment.
// What is followed is where the boxes of the check and of the label are and how large.
// Not covered either: a segment with an icon of its own, which fades into the check, a
// segment without a label, a row of multiple choice, and a disabled segment.
private fun segmentedButtonScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "segmented_button/$name",
        widthDp = 240,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(check, label),
    ) { state ->
        val selected = selectedAtFirst != state.triggered
        val colors =
            SegmentedButtonDefaults.colors(
                activeContainerColor = container,
                activeBorderColor = container,
                inactiveContainerColor = container,
                inactiveBorderColor = container,
            )
        SingleChoiceSegmentedButtonRow(Modifier.align(Alignment.Center).width(200.dp)) {
            SegmentedButton(
                selected = selected,
                onClick = {},
                shape = SegmentedButtonDefaults.itemShape(index = 0, count = 2),
                colors = colors,
                icon = {
                    SegmentedButtonDefaults.Icon(
                        active = selected,
                        activeContent = {
                            // The row asks its icon to be as high as the label: the square
                            // keeps its size inside that room, as an icon is drawn in it.
                            Box(
                                Modifier.wrapContentSize()
                                    .size(SegmentedButtonDefaults.IconSize)
                                    .background(check.color)
                            )
                        },
                    )
                },
                label = { Box(Modifier.size(34.5.dp, 20.dp).background(label.color)) },
            )
            SegmentedButton(
                selected = false,
                onClick = {},
                shape = SegmentedButtonDefaults.itemShape(index = 1, count = 2),
                colors = colors,
                label = {},
            )
        }
    }

val segmentedButtonScenes =
    listOf(
        segmentedButtonScene("select", selectedAtFirst = false),
        segmentedButtonScene("deselect", selectedAtFirst = true),
    )
