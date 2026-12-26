// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3Api::class)

package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ModalBottomSheet
import androidx.compose.material3.SheetValue
import androidx.compose.material3.rememberBottomSheetState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene
import com.example.composereference.SceneState

// The surface of the sheet, with the drag handle in it. The scrim is the component's own.
private val sheet = Part("sheet", Color(0xFFFF00FF))

// The modal sheet is a dialog, a window of its own that covers the screen: the scene is as
// large as the screen, so that the sheet stands at the scene's bottom.
private fun bottomSheetScene(name: String, content: @Composable (SceneState) -> Unit) =
    Scene(
        id = "bottom_sheet/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(sheet),
    ) { state ->
        content(state)
    }

// A sheet between hidden and expanded, without the stop in between, with a content of a
// fixed height. hide() is called on its state as an app calls it.
@Composable
private fun Sheet(hide: Boolean) {
    val sheetState =
        rememberBottomSheetState(
            initialValue = SheetValue.Hidden,
            enabledValues = setOf(SheetValue.Hidden, SheetValue.Expanded),
        )
    ModalBottomSheet(
        onDismissRequest = {},
        sheetState = sheetState,
        containerColor = sheet.color,
    ) {
        Box(Modifier.fillMaxWidth().height(200.dp))
    }
    LaunchedEffect(hide) { if (hide) sheetState.hide() }
}

val bottomSheetScenes =
    listOf(
        // The sheet enters the composition and shows itself.
        bottomSheetScene("open") { state -> if (state.triggered) Sheet(hide = false) },
        // The sheet has opened before the first picture.
        bottomSheetScene("close") { state -> Sheet(hide = state.triggered) },
    )
