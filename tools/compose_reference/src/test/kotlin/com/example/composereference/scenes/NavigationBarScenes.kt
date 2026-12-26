// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.size
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.NavigationBarItemDefaults
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The indicator of the destination in the middle, the one that is followed.
private val indicator = Part("indicator", Color(0xFFFF00FF))

// The bar's container. The indicator fades while it changes its width (the item's
// graphicsLayer alpha), and a marker that fades over a color far from it is only found from
// half its opacity on. Over this color, which is just farther than a half from the marker
// (128 of 255 in green, the body of a part ends at 127), the indicator is found from an
// opacity of 1/128 on, and the measuring takes the background's closeness out again
// (m3series/measure.py, steps 1 and 3). Nothing else is in the bar around the indicator:
// a darker pixel there would be taken for the background.
private val bar = Color(0xFFFF80FF)

// An icon's room without an icon: a pixel of an icon on the indicator would be taken for
// the background of the measuring.
@Composable
private fun NoIcon() {
    Box(Modifier.size(24.dp))
}

// A bar of three destinations without labels as wide as the scene. The choice goes between
// the first destination and the one in the middle; the indicators of the others keep their
// own color.
//
// Not compared by these scenes: the indicator's opacity. What is followed is where the
// indicator is and how large; the bar is painted #FF80FF only so that the fading indicator
// can be measured from a low opacity on. Not covered either: the label behavior
// OnlyShowSelected, where the icon and the label move by the fast spatial spring; these
// destinations have no labels.
private fun navigationBarScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "navigation_bar/$name",
        widthDp = 240,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(indicator),
    ) { state ->
        val selected = selectedAtFirst != state.triggered
        NavigationBar(containerColor = bar) {
            NavigationBarItem(selected = !selected, onClick = {}, icon = { NoIcon() })
            NavigationBarItem(
                selected = selected,
                onClick = {},
                icon = { NoIcon() },
                colors = NavigationBarItemDefaults.colors(indicatorColor = indicator.color),
            )
            NavigationBarItem(selected = false, onClick = {}, icon = { NoIcon() })
        }
    }

val navigationBarScenes =
    listOf(
        navigationBarScene("select", selectedAtFirst = false),
        navigationBarScene("deselect", selectedAtFirst = true),
    )
