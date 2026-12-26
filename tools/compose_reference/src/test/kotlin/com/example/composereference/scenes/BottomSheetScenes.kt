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
import com.example.composereference.Gesture
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene
import com.example.composereference.SceneState
import com.example.composereference.gesture

// The surface of the sheet, with the drag handle in it. The scrim is the component's own.
private val sheet = Part("sheet", Color(0xFFFF00FF))

// The modal sheet is a dialog, a window of its own that covers the screen: the scene is as
// large as the screen, so that the sheet stands at the scene's bottom.
private fun bottomSheetScene(
    name: String,
    gesture: Gesture? = null,
    still: Boolean = false,
    content: @Composable (SceneState) -> Unit,
) =
    Scene(
        id = "bottom_sheet/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        // a scene with a gesture has pictures 16 ms apart, the others 8 ms
        durationMs = if (gesture != null) 608 else 600,
        parts = listOf(sheet),
        gesture = gesture,
        still = still,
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

// The gestures on the open sheet, which is 248 high (the content and 48 for the drag
// handle) and has its top at 152: between open and hidden lie 248.
//
// Every one begins at (120, 200) with a stroke of 32 upwards in two frames. An open sheet
// goes no higher, on both sides; the stroke is there for the distances a finger has to go
// before a drag begins, which are not the same: the original's is the touch slop of the
// platform (8 dp), and the first move is counted less that distance; the port's is 18,
// and the drag begins where the finger is then (the port's README, "BottomSheet"). After
// the stroke both sides are dragging, and both have the sheet where it was, so from the
// turn at y = 168 on the sheet is down by exactly as much as the finger is below 168.
//
// No two moves that follow each other go the same distance while the sheet follows the
// finger. The original would leave out every second one of them: a move is not handed on
// when the finger is at the same place of the sheet as at the move before, which it is
// when the sheet has moved by as much as the finger moves now (compose ui 1.12.0,
// input/pointer/HitPathTracker.kt, Node.buildCache and hasPositionChanged; the flag
// ComposeUiFlags.isTriggerMoveEventsWhenLocationHasNotChangedEnabled is off). A real
// finger never moves by the same fraction of a pixel twice; whole steps do.
//
// Where a sheet goes when the finger lets go:
// - the original (compose foundation 1.12.0, gestures/AnchoredDraggable.kt, computeTarget
//   and AnchoredDraggableMinFlingVelocity; compose material3 1.5.0, SheetDefaults.kt,
//   BottomSheetDefaults.PositionalThreshold, and BottomSheet.kt, the fling behavior of
//   ModalBottomSheet): with no velocity to the closer end, so hidden below the half (124);
//   at 125 dp a second or faster where the finger was going; slower than that hidden when
//   it was going down and the sheet is 56 or more below open, open when it was going up
//   and the sheet is 56 or more above hidden. The velocity is the tracker's fit of a
//   parabola to the moves of the last 100 ms (compose ui 1.12.0,
//   input/pointer/util/VelocityTracker.kt), and none when the finger is lifted more than
//   40 ms after the last move that went anywhere (PlatformVelocityTracker.kt).
// - the port (src/material3/bottomsheet/bottomsheetmotion.h, closesOnRelease): hidden when
//   the finger went down faster than 700 a second, or else when less than half of the sheet
//   is above the edge; the velocity is Qt's estimate, 0.7 of the last move's distance over
//   the time between the last two events (Qt 6.11.3: gui/kernel/qeventpoint.cpp,
//   QMutableEventPoint::setTimestamp).
private val turn = arrayOf(Triple(0, 120, 200), Triple(16, 120, 184), Triple(32, 120, 168))

// Down by 48, slower and slower (20, 13, 8, 4, 2, 1), and held for 160 ms. The original
// has no velocity (the finger is lifted 160 ms after its last move) and is 48 from open:
// open by the closer end, and also by every rule for a slow finger (48 is less than 56).
// The port has 4 a second downwards (0.7 * 1 / 0.160 s) against 700, and 200 of 248 above
// the edge against 124: open.
private val releaseUp =
    gesture(
        *turn,
        Triple(48, 120, 188),
        Triple(64, 120, 201),
        Triple(80, 120, 209),
        Triple(96, 120, 213),
        Triple(112, 120, 215),
        Triple(128, 120, 216),
        Triple(288, 120, 216),
    )

// Down by 140, faster and faster (8, 12, 16, 20, 24, 28, 32: a parabola, which the
// original's tracker fits exactly), and let go on the way. The original has 2125 a second
// ((32 + 4 / 2) / 0.016 s) against 125, and is 140 from open against 124 and 56: hidden by
// the velocity and by the place. The port has 1400 (0.7 * 32 / 0.016 s) against 700, and
// 108 of 248 above the edge against 124: hidden by the velocity and by the place. Both
// hand the spring less than that: 108 above the edge is inside the last 125
// (BottomSheetDefaults.BoundaryDampeningZone), which leaves (108 / 125)^2 of it.
private val releaseDown =
    gesture(
        *turn,
        Triple(48, 120, 176),
        Triple(64, 120, 188),
        Triple(80, 120, 204),
        Triple(96, 120, 224),
        Triple(112, 120, 248),
        Triple(128, 120, 276),
        Triple(144, 120, 308),
    )

// On upwards at 1000 a second, 16 a frame, and let go on the way: the sheet is on its end
// and stays there, whatever the velocity (compose foundation 1.12.0,
// gestures/AnchoredDraggable.kt, animateTo: nothing is animated from the target to itself;
// the port's README, "BottomSheet": "one that is let go open and at rest stays as it is").
// The sheet does not follow the finger here, so equal steps are all handed on.
private val swipeUp =
    gesture(*turn, Triple(48, 120, 152), Triple(64, 120, 136), Triple(80, 120, 120))

// Down by 176 and back up by 24, and let go on the way up, 152 below open: below the half
// with the finger going up. The steps are 40, 56, 50 and then 16, 10, 4, -2, -8, -14: the
// last seven points lie on a parabola, which the original's tracker fits exactly.
// Here the two sides do not do the same, and the port says so (README.md, "Known
// differences from the original", BottomSheet: "Where that rule and Compose's fling
// disagree (a sheet below its half that is thrown upwards closes here), the spring gets no
// velocity"):
// - the original has 1062 a second upwards ((-14 - 6 / 2) / 0.016 s) against 125, and goes
//   where the finger was going: it opens, its spring with that velocity. (Upwards nothing
//   is taken from the velocity, BottomSheet.kt: only a velocity downwards is dampened.)
// - the port has 612 upwards (0.7 * 14 / 0.016 s), which is not faster than 700 downwards,
//   and 96 of 248 above the edge against 124: by the rule of the library it is ported from
//   it closes. Its spring is handed no velocity, since the finger's points away from where
//   the sheet goes and is 125 or more (bottomsheetmotion.h, handedVelocity).
// What the comparison shows of this pair is that difference, and nothing to enter.
private val swipeUpBelowHalf =
    gesture(
        *turn,
        Triple(48, 120, 208),
        Triple(64, 120, 264),
        Triple(80, 120, 314),
        Triple(96, 120, 330),
        Triple(112, 120, 340),
        Triple(128, 120, 344),
        Triple(144, 120, 342),
        Triple(160, 120, 334),
        Triple(176, 120, 320),
    )

val bottomSheetScenes =
    listOf(
        // The sheet enters the composition and shows itself.
        bottomSheetScene("open") { state -> if (state.triggered) Sheet(hide = false) },
        // The sheet has opened before the first picture.
        bottomSheetScene("close") { state -> Sheet(hide = state.triggered) },
        // The open sheet is dragged down a little and let go at rest: it goes back up.
        bottomSheetScene("release_up", gesture = releaseUp) { Sheet(hide = false) },
        // The open sheet is thrown down: it goes on down and is hidden.
        bottomSheetScene("release_down", gesture = releaseDown) { Sheet(hide = false) },
        // The open sheet is dragged down past its half and let go on the way back up, still
        // below the half: the original opens it, the port closes it.
        bottomSheetScene("swipe_up_below_half", gesture = swipeUpBelowHalf) {
            Sheet(hide = false)
        },
        // A swipe upwards on the open sheet moves nothing.
        bottomSheetScene("swipe_up_rest", gesture = swipeUp, still = true) {
            Sheet(hide = false)
        },
    )
