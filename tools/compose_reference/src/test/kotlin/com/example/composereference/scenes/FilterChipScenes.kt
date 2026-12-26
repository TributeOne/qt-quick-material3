// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.material3.FilterChip
import androidx.compose.material3.FilterChipDefaults
import androidx.compose.material3.Text
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.example.composereference.Part
import com.example.composereference.Scene

// The chip's container, in one color whether the chip is selected or not: its width is the
// measure of the leading slot, which opens and closes beside the label.
private val container = Part("container", Color(0xFFFF00FF))

// A chip in the middle of the box that has a leading icon while it is selected, as an app
// gives a filter chip its check mark: the component has none of its own. The icon is its
// room alone, of the size of a chip's icon. The chip has no border: the one of a chip that
// is not selected would cover the container's edge in another color.
private fun filterChipScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "filter_chip/$name",
        widthDp = 160,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(container),
    ) { state ->
        val selected = selectedAtFirst != state.triggered
        FilterChip(
            selected = selected,
            onClick = {},
            label = { Text("Label") },
            modifier = Modifier.align(Alignment.Center),
            leadingIcon =
                if (selected) {
                    { Box(Modifier.size(FilterChipDefaults.IconSize)) }
                } else {
                    null
                },
            colors =
                FilterChipDefaults.filterChipColors(
                    containerColor = container.color,
                    selectedContainerColor = container.color,
                ),
            border = null,
        )
    }

val filterChipScenes =
    listOf(
        filterChipScene("select", selectedAtFirst = false),
        filterChipScene("deselect", selectedAtFirst = true),
    )
