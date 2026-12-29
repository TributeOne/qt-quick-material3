// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.interaction.DragInteraction
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.ListItem
import androidx.compose.material3.ListItemDefaults
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// What a slit at the end of the item shows of its container: its height says how round the
// two corners there are (CornerSlit.kt).
private val corner = Part("corner", Color(0xFFFF00FF))

// A list item that is dragged or not: the original has no list whose items change places, but
// its ListItem has the look of a dragged one, which it takes from the drag interactions of its
// interaction source (ListItem.kt:1411-1449, 1493-1515). That look is what the port puts behind
// the dragged row of its ReorderableListView.
//
// The container has the marker color in both states. The corners of a dragged one are the
// default, 16 (tokens/ReorderListTokens.kt:37-38), and the spring between both shapes is the
// original's (FastSpatial, ListItem.kt:1504). At rest they are 4 here and not 0, where the
// port's begin: the expressive spring goes past its end, and the original throws on the way to
// square corners ("Corner size in Px can't be negative", foundation: CornerBasedShape.kt:125).
// The port's go no further than 0 (ReorderableListProxy.qml), and its scene takes the same two
// ends as this one. The elevation is 0 in both states: a shadow
// would lie on the white around the corners. The ripple, which draws a layer over a dragged
// item, is left out: the port has none there.
//
// Not covered by these scenes: the elevation, and the color of the container.
@Composable
private fun MarkedListItem(modifier: Modifier, dragged: Boolean) {
    val interactions = remember { MutableInteractionSource() }
    val drag = remember { DragInteraction.Start() }
    CompositionLocalProvider(LocalRippleConfiguration provides null) {
        ListItem(
            onClick = {},
            modifier = modifier.cornerSlit(atEnd = true).size(200.dp, 56.dp),
            shapes = ListItemDefaults.shapes(shape = RoundedCornerShape(4.dp)),
            colors =
                ListItemDefaults.colors(
                    containerColor = corner.color,
                    draggedContainerColor = corner.color,
                ),
            elevation = ListItemDefaults.elevation(elevation = 0.dp, draggedElevation = 0.dp),
            interactionSource = interactions,
        ) {}
    }
    // After the item: an interaction reaches only who listens already, and the effects of a
    // composition begin in their order.
    LaunchedEffect(dragged) {
        interactions.emit(if (dragged) drag else DragInteraction.Stop(drag))
    }
}

private fun reorderableListViewScene(name: String, dragged: (Boolean) -> Boolean) =
    Scene(
        id = "reorderable_list_view/$name",
        widthDp = 240,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(corner),
    ) { state ->
        MarkedListItem(Modifier.align(Alignment.Center), dragged(state.triggered))
    }

val reorderableListViewScenes =
    listOf(
        // The corners go from 4 to 16.
        reorderableListViewScene("lift") { triggered -> triggered },
        // And back.
        reorderableListViewScene("drop") { triggered -> !triggered },
    )
