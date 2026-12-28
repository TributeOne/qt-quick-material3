// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.NavigationRail
import androidx.compose.material3.NavigationRailItem
import androidx.compose.material3.NavigationRailItemDefaults
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The indicator of the destination in the middle, the one that is followed.
private val indicator = Part("indicator", Color(0xFFFF00FF))

// The rail's container, just farther than a half from the marker, so that the indicator is found
// from a low opacity on: as in NavigationBarScenes.kt, which says why.
private val rail = Color(0xFFFF80FF)

// An icon's room without an icon: a pixel of an icon on the indicator would be taken for
// the background of the measuring.
@Composable
private fun NoIcon() {
    Box(Modifier.size(24.dp))
}

// A rail of three destinations, 81 wide and not the rail's own 80 so that the edges of the port's
// indicator end near whole device pixels: 22.4 wide in the middle of 81,
// its left edge is at 87.9 of them, in the middle of 80 at 86.4. While it fades, its last pictures
// are one level of 255 away from the rail's color, and a pixel that is covered by a half is in the
// measured box in one picture and not in the next. The scene is 82 wide because the capture of the
// port needs an even number of device pixels.
//
// Each destination has an empty label that is always shown: an item without a label has an
// indicator of 56 x 56 here, one with a label the 56 x 32 that the port has always. The choice
// goes between the first destination and the one in the middle; the indicators of the others keep
// their own color.
//
// Not compared by these scenes: the indicator's opacity, and the way of a label that is shown
// with the choice only, as in NavigationBarScenes.kt.
private fun navigationRailScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "navigation_rail/$name",
        widthDp = 82,
        heightDp = 184,
        durationMs = 600,
        parts = listOf(indicator),
    ) { state ->
        val selected = selectedAtFirst != state.triggered
        NavigationRail(
            modifier = Modifier.width(81.dp),
            containerColor = rail,
            windowInsets = WindowInsets(0, 0, 0, 0),
        ) {
            NavigationRailItem(
                selected = !selected,
                onClick = {},
                icon = { NoIcon() },
                label = {},
            )
            NavigationRailItem(
                selected = selected,
                onClick = {},
                icon = { NoIcon() },
                label = {},
                colors = NavigationRailItemDefaults.colors(indicatorColor = indicator.color),
            )
            NavigationRailItem(selected = false, onClick = {}, icon = { NoIcon() }, label = {})
        }
    }

val navigationRailScenes =
    listOf(
        navigationRailScene("select", selectedAtFirst = false),
        navigationRailScene("deselect", selectedAtFirst = true),
    )
