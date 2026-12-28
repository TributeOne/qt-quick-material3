// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.width
import androidx.compose.material3.DrawerValue
import androidx.compose.material3.ModalDrawerSheet
import androidx.compose.material3.ModalNavigationDrawer
import androidx.compose.material3.rememberDrawerState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.RectangleShape
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene
import com.example.composereference.SceneState

// The sheet of the drawer. The scrim is the component's own.
private val drawer = Part("drawer", Color(0xFFFF00FF))

// A modal drawer whose state is opened and closed as an app does it. Its sheet is 180 wide, so
// that it can be seen beyond open in a screen of 240, and has no rounded corners, so that its box
// is all marker. The drawer state is handed to the sheet: it then grows at its left as it goes
// beyond open, by the share its way has of the widest sheet, 360 (NavigationDrawer.kt:853, 922),
// so with this sheet by half of what would keep it at the edge.
//
// No scene with a gesture: where a drag settles and how is the rule of the library the port is
// from, a fling of its own (material_ui 1.14.0: drawer.dart:653-675), and not Compose's.
@Composable
private fun Drawer(open: Boolean, atStart: DrawerValue) {
    val drawerState = rememberDrawerState(atStart)
    ModalNavigationDrawer(
        drawerState = drawerState,
        drawerContent = {
            ModalDrawerSheet(
                drawerState = drawerState,
                modifier = Modifier.width(180.dp),
                drawerShape = RectangleShape,
                drawerContainerColor = drawer.color,
            ) {}
        },
    ) {
        Box(Modifier.fillMaxSize())
    }
    LaunchedEffect(open) { if (open) drawerState.open() else drawerState.close() }
}

private fun drawerScene(name: String, content: @Composable (SceneState) -> Unit) =
    Scene(
        id = "drawer/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(drawer),
    ) { state ->
        content(state)
    }

val drawerScenes =
    listOf(
        // By the default spatial spring (NavigationDrawer.kt:354).
        drawerScene("open") { state -> Drawer(state.triggered, DrawerValue.Closed) },
        // By the fast effects spring (NavigationDrawer.kt:355).
        drawerScene("close") { state -> Drawer(!state.triggered, DrawerValue.Open) },
    )
