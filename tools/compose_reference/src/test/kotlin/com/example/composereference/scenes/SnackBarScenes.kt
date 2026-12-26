// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Snackbar
import androidx.compose.material3.SnackbarDefaults
import androidx.compose.material3.SnackbarDuration
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.remember
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// The bar's container.
private val bar = Part("bar", Color(0xFFFF00FF))

// What lies below the bar. The bar fades while it changes its size, and a marker that fades
// over a color far from it is only found from half its opacity on. Over this color, which
// is just farther than a half from the marker (128 of 255 in green, the body of a part ends
// at 127), the bar is found from an opacity of 1/128 on, and the measuring takes the
// background's closeness out again (m3series/measure.py, steps 1 and 3;
// NavigationBarScenes.kt).
private val page = Color(0xFFFF80FF)

// The room a snackbar keeps around itself (Snackbar.kt, the Snackbar of a SnackbarData:
// modifier.padding(12.dp)).
private val MARGIN = 12.dp

// A snackbar without a text at the bottom of the box, shown by its host. It stays until it
// is dismissed (SnackbarDuration.Indefinite), so that no time of its own ends the scene.
// With the trigger it is shown, or the one that is shown is dismissed.
//
// The bar is the Snackbar that the one of a SnackbarData is made of, with the room that
// one keeps around itself, drawn through a clip to its own shape: its shadow, which it has
// no parameter for, darkens the page around the bar, and what is darker than the page is
// closer to the marker. The host scales and fades this box as it does every bar.
//
// Not compared by these scenes: the opacity of the bar. What is followed is where the
// container is and how large; the page is painted #FF80FF only so that the fading bar can
// be measured from a low opacity on. Not covered either: the text, an action and a close
// icon, the time a bar stays, and a bar that is shown again while it leaves.
private fun snackBarScene(name: String, shownAtFirst: Boolean) =
    Scene(
        id = "snack_bar/$name",
        widthDp = 240,
        heightDp = 120,
        durationMs = 600,
        parts = listOf(bar),
    ) { state ->
        val host = remember { SnackbarHostState() }
        val shown = shownAtFirst != state.triggered
        Box(Modifier.matchParentSize().background(page))
        SnackbarHost(host, Modifier.align(Alignment.BottomCenter)) {
            Box(Modifier.padding(MARGIN).clip(SnackbarDefaults.shape)) {
                Snackbar(containerColor = bar.color) {}
            }
        }
        LaunchedEffect(shown) {
            if (shown) {
                host.showSnackbar("", duration = SnackbarDuration.Indefinite)
            } else {
                host.currentSnackbarData?.dismiss()
            }
        }
    }

val snackBarScenes =
    listOf(
        snackBarScene("show", shownAtFirst = false),
        snackBarScene("hide", shownAtFirst = true),
    )
