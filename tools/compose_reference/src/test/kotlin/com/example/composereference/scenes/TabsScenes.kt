// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.material3.PrimaryTabRow
import androidx.compose.material3.Tab
import androidx.compose.material3.TabRowDefaults
import androidx.compose.material3.Text
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.Dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The indicator below the chosen tab.
private val indicator = Part("indicator", Color(0xFFFF00FF))

// The labels of the three tabs. The first is so short that its indicator has the least
// width, 24; the last is longer, so the indicator changes its width on its way.
private val labels = listOf("A", "B", "Wider")

// A row of three primary tabs as wide as the scene, at its top. The choice goes from the
// first tab to the last with the trigger: the indicator moves its place and, since it is as
// wide as the label above it, its width. The row has no divider: the line would lie under
// the indicator's lower edge in another color. The labels take their room and are not
// drawn: the edges of their letters, a mix of the label's color and the row's, are close
// enough to the marker to be taken for the indicator.
//
// Not compared by this scene: the colors of the labels, which change with the choice. Not
// covered either: a row that scrolls, secondary tabs, whose indicator is as wide as the
// tab, and a choice that changes on the way.
private val select =
    Scene(
        id = "tabs/select",
        widthDp = 240,
        heightDp = 80,
        durationMs = 800,
        parts = listOf(indicator),
    ) { state ->
        val chosen = if (state.triggered) labels.lastIndex else 0
        PrimaryTabRow(
            selectedTabIndex = chosen,
            indicator = {
                TabRowDefaults.PrimaryIndicator(
                    modifier = Modifier.tabIndicatorOffset(chosen, matchContentSize = true),
                    width = Dp.Unspecified,
                    color = indicator.color,
                )
            },
            divider = {},
        ) {
            labels.forEachIndexed { index, label ->
                Tab(
                    selected = index == chosen,
                    onClick = {},
                    text = { Text(label, color = Color.Transparent) },
                )
            }
        }
    }

val tabsScenes = listOf(select)
