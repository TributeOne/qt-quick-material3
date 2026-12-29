// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.material3.DropdownMenuGroup
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.DropdownMenuPopup
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.MenuAnchorPosition
import androidx.compose.material3.MenuDefaults
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene

// A submenu. The library has no type for one; the sample its documentation names puts another
// popup at the end of an item (Menu.kt:194-196, 250-252; MenuAnchorPosition.End, Menu.kt:1734-
// 1785), and that is what these scenes play: a popup of one group of three entries, 120 wide and
// 148 high, beside an item of 80 by 48 at (16, 100). What stays where it is while the popup is
// scaled is its side at the item, at the middle of what it has in common with the item's height
// (Menu.kt:2216-2242).
//
// The colors of the surface and of the page are those of MenuScenes.kt, for the same reasons.
private val surface = Part("surface", Color(0xFFFF00FF))
private val page = Color(0xFFFF80FF)

private fun submenuScene(name: String, openAtFirst: Boolean) =
    Scene(
        id = "menu/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(surface),
    ) { state ->
        Box(Modifier.matchParentSize().background(page))
        Box(Modifier.padding(start = 16.dp, top = 100.dp).size(80.dp, 48.dp)) {
            DropdownMenuPopup(
                expanded = openAtFirst != state.triggered,
                onDismissRequest = {},
                popupPositionProvider =
                    MenuDefaults.rememberDropdownMenuPopupPositionProvider(MenuAnchorPosition.End),
            ) {
                DropdownMenuGroup(
                    shapes = MenuDefaults.groupShape(0, 1),
                    containerColor = surface.color,
                    shadowElevation = 0.dp,
                ) {
                    repeat(3) {
                        DropdownMenuItem(
                            onClick = {},
                            text = {},
                            shape = MenuDefaults.itemShape(it, 3).shape,
                        )
                    }
                }
            }
        }
    }

val submenuScenes =
    listOf(
        submenuScene("open_submenu", openAtFirst = false),
    )
