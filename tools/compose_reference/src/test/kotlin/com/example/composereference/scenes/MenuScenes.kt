// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.DropdownMenu
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene

// The menu's surface.
private val surface = Part("surface", Color(0xFFFF00FF))

// What lies below the menu. The menu fades while it changes its size, and a marker that
// fades over a color far from it is only found from half its opacity on. Over this color,
// which is just farther than a half from the marker (128 of 255 in green, the body of a
// part ends at 127), the surface is found from an opacity of 1/128 on, and the measuring
// takes the background's closeness out again (m3series/measure.py, steps 1 and 3;
// NavigationBarScenes.kt). The menu has no shadow for the same reason: a shadow darkens
// this color around the surface, and what is darker than it is closer to the marker.
private val page = Color(0xFFFF80FF)

// A menu of three entries without texts, 112 wide and 160 high, whose upper left corner is
// at (16, 48) of the scene: below a point that far in, and 48 below the top, the least
// distance the menu keeps from the upper edge of the window. It is opened or closed with
// the trigger. The scene is as large as the screen: the menu is a window of its own, and
// the picture of all windows together is the box around them, which is the scene's box
// only when that is the whole screen.
//
// Not compared by these scenes: the opacity of the menu. What is followed is where the
// surface is and how large; the page is painted #FF80FF only so that the fading surface can
// be measured from a low opacity on. Not covered either: the entries, their texts and
// their ink, the shadow, a menu that scrolls or is moved away from an edge, and a menu that
// is closed while it opens.
private fun menuScene(name: String, openAtFirst: Boolean) =
    Scene(
        id = "menu/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(surface),
    ) { state ->
        Box(Modifier.matchParentSize().background(page))
        Box(Modifier.padding(start = 16.dp, top = 48.dp)) {
            DropdownMenu(
                expanded = openAtFirst != state.triggered,
                onDismissRequest = {},
                containerColor = surface.color,
                shadowElevation = 0.dp,
            ) {
                repeat(3) { DropdownMenuItem(text = {}, onClick = {}) }
            }
        }
    }

val menuScenes =
    listOf(
        menuScene("open", openAtFirst = false),
        menuScene("close", openAtFirst = true),
    )
