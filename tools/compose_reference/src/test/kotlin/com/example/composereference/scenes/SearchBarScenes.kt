// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3Api::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.ExpandedDockedSearchBarWithGap
import androidx.compose.material3.ExpandedFullScreenContainedSearchBar
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.SearchBar
import androidx.compose.material3.SearchBarDefaults
import androidx.compose.material3.SearchBarState
import androidx.compose.material3.SearchBarValue
import androidx.compose.material3.rememberContainedSearchBarState
import androidx.compose.material3.rememberSearchBarWithGapState
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene

// The field of the expanded search bar, without a text and icons.
private val field = Part("field", Color(0xFFFF00FF))

// Contained: a square at the upper left of the content, which shows where the content is. It
// fades, and is found from half its opacity on.
private val content = Part("content", Color(0xFF00FFFF))

// Docked: the surface of the suggestions, which does not fade.
private val dropdown = Part("dropdown", Color(0xFF00FFFF))

// Docked: a square in the middle of the suggestions, which shows how they slide in. It fades.
private val row = Part("row", Color(0xFFFFFF00))

// The bar the expanded one grows from: 160 x 56 at (30, 100), white as the page below it.
@Composable
private fun CollapsedBar(state: SearchBarState) {
    Box(Modifier.padding(start = 30.dp, top = 100.dp).width(160.dp)) {
        SearchBar(
            state = state,
            inputField = { Box(Modifier.fillMaxWidth().height(56.dp)) },
            colors = SearchBarDefaults.colors(containerColor = Color.White),
        )
    }
}

@Composable
private fun Field() {
    Box(Modifier.fillMaxWidth().height(56.dp).background(field.color))
}

@Composable
private fun Play(state: SearchBarState, triggered: Boolean, openAtFirst: Boolean) {
    LaunchedEffect(triggered) {
        if (triggered) {
            if (openAtFirst) state.animateToCollapsed() else state.animateToExpanded()
        }
    }
}

private fun initialValue(openAtFirst: Boolean) =
    if (openAtFirst) SearchBarValue.Expanded else SearchBarValue.Collapsed

// The full-screen search bar with a contained field, over the whole scene, which is as large as
// the screen since the expanded bar is a dialog. Its page is white, so that only the field and
// the content are found; that it fades is not compared here, and neither are the insets of the
// window, which are none.
private fun fullScreenScene(name: String, openAtFirst: Boolean) =
    Scene(
        id = "search_bar/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(field, content),
    ) { state ->
        val search = rememberContainedSearchBarState(initialValue = initialValue(openAtFirst))
        CollapsedBar(search)
        ExpandedFullScreenContainedSearchBar(
            state = search,
            inputField = { Field() },
            colors = SearchBarDefaults.colors(containerColor = Color.White),
            windowInsets = { WindowInsets(0, 0, 0, 0) },
        ) {
            Box(Modifier.size(40.dp).background(content.color))
        }
        Play(search, state.triggered, openAtFirst)
    }

// The docked search bar whose suggestions, 120 high, lie on a surface of their own below a gap.
// The scrim is the component's own and is not compared.
private fun dockedScene(name: String, openAtFirst: Boolean) =
    Scene(
        id = "search_bar/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 800,
        parts = listOf(field, dropdown, row),
    ) { state ->
        val search = rememberSearchBarWithGapState(initialValue = initialValue(openAtFirst))
        CollapsedBar(search)
        ExpandedDockedSearchBarWithGap(
            state = search,
            inputField = { Field() },
            colors = SearchBarDefaults.colors(containerColor = dropdown.color),
        ) {
            Box(Modifier.fillMaxWidth().height(120.dp)) {
                Box(
                    Modifier.padding(start = 60.dp, top = 40.dp)
                        .size(40.dp)
                        .background(row.color)
                )
            }
        }
        Play(search, state.triggered, openAtFirst)
    }

val searchBarScenes =
    listOf(
        fullScreenScene("full_screen_open", openAtFirst = false),
        fullScreenScene("full_screen_close", openAtFirst = true),
        dockedScene("docked_open", openAtFirst = false),
        dockedScene("docked_close", openAtFirst = true),
    )
