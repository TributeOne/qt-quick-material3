// SPDX-License-Identifier: BSD-3-Clause
package com.example.composereference.scenes

import androidx.compose.material3.Switch
import androidx.compose.material3.SwitchDefaults
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import com.example.composereference.Part
import com.example.composereference.Scene

private val thumb = Part("thumb", Color(0xFFFF00FF))

// The track has one color and its border the same one in both states: a second part,
// which rests.
private val track = Part("track", Color(0xFF00FFFF))

private fun switchScene(name: String, checkedAtFirst: Boolean) =
    Scene(
        id = "switch/$name",
        widthDp = 120,
        heightDp = 80,
        durationMs = 600,
        parts = listOf(thumb, track),
    ) { state ->
        Switch(
            checked = checkedAtFirst != state.triggered,
            onCheckedChange = {},
            modifier = Modifier.align(Alignment.Center),
            colors =
                SwitchDefaults.colors(
                    checkedThumbColor = thumb.color,
                    uncheckedThumbColor = thumb.color,
                    checkedTrackColor = track.color,
                    uncheckedTrackColor = track.color,
                    checkedBorderColor = track.color,
                    uncheckedBorderColor = track.color,
                ),
        )
    }

val switchScenes =
    listOf(
        switchScene("on", checkedAtFirst = false),
        switchScene("off", checkedAtFirst = true),
    )
