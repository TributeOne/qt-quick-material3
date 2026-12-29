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
// Every one but the short fling begins at (120, 200) with a stroke of 32 upwards in two
// frames. An open sheet goes no higher, on both sides; the stroke is there for the
// distances a finger has to go before a drag begins, which are not the same: the
// original's is the touch slop of the platform (16 dp in these runs, README.md, "The
// distance before a drag begins"), and the first move is counted less
// that distance; the port's is 18, and the drag begins where the finger is then (the
// port's docs/components.md, "BottomSheet"). After the stroke both sides are dragging, and
// both have
// the sheet where it was, so from the turn at y = 168 on the sheet is down by exactly as
// much as the finger is below 168.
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
// the port's docs/components.md, "BottomSheet": "one that is let go open and at rest stays
// as it is").
// The sheet does not follow the finger here, so equal steps are all handed on.
private val swipeUp =
    gesture(*turn, Triple(48, 120, 152), Triple(64, 120, 136), Triple(80, 120, 120))

// Down by 76 and back up by 42, and let go on the way up, 34 below open: above the half
// with the finger going up. The steps are 28 and then 26, 16, 6, -4, -14, -24: the last
// seven points lie on a parabola, which the original's tracker fits exactly. The sheet is
// never more than 76 below open, against the half at 124. The original has 1812 a second
// upwards ((-24 - 10 / 2) / 0.016 s) against 125 and goes where the finger was going:
// open. The port has no velocity downwards against its 700, and 214 of 248 above the edge
// against 124: open. Both hand their spring the velocity upwards (upwards nothing is taken
// from it, BottomSheet.kt: only a velocity downwards is dampened), and the sheet ends on
// its end, not beyond it.
private val swipeUpAboveHalf =
    gesture(
        *turn,
        Triple(48, 120, 196),
        Triple(64, 120, 222),
        Triple(80, 120, 238),
        Triple(96, 120, 244),
        Triple(112, 120, 240),
        Triple(128, 120, 226),
        Triple(144, 120, 202),
    )

// A short fling downwards, 64 ms in all, without the stroke upwards first: down by 144,
// faster and faster (24, 32, 40, 48: a parabola), and let go on the way. The first move,
// 24 down, is farther than the distance a finger has to go before a drag begins on either
// side (16 dp in the original, 18 in the port), so both sides begin their drag with the
// same event, the move at 16 ms. That is what this gesture is for: the original gives its
// velocity tracker the touch-down, the move that begins the drag and the moves after it,
// and none of the moves before the drag began (compose foundation 1.12.0,
// gestures/Draggable.kt:1107-1109 and 1132-1150, with
// ComposeFoundationFlags.isDraggableVelocityTrackerFixEnabled false), which shows only in a
// fling shorter than the 100 ms the tracker looks back. The original has about 3250 a
// second ((48 + 8 / 2) / 0.016 s) against 125, the port against its 700: both hide the
// sheet by the velocity. When the finger is lifted the sheet is 128 below open in the
// original, as measured in its first picture (of the first move's 24 it follows 8), and
// 120 in the port (its drag begins where the finger is then): the two series begin 8
// apart.
private val flingDownShort =
    gesture(
        Triple(0, 120, 200),
        Triple(16, 120, 224),
        Triple(32, 120, 256),
        Triple(48, 120, 296),
        Triple(64, 120, 344),
    )

// No scene: an open sheet that is dragged below its half and let go on the way back up.
// There the two sides do not go to the same end, on purpose. The original opens it: a
// finger going up at 125 dp a second or faster sends the sheet where it was going. The
// port closes it, by the close rule of the library it is ported from, which it keeps:
// only a fling downwards above 700 a second decides by itself, and otherwise a sheet with
// less than its half above the edge closes (material_ui 1.14.0: bottom_sheet.dart:330-338;
// docs/components.md, "BottomSheet": "whether the sheet closes is still the original's rule
// (700 px/s downwards, or below its half)", and docs/known-differences.md, "Known differences
// from the original",
// BottomSheet: "Where that rule and Compose's fling disagree (a sheet below its half that
// is thrown upwards closes here), the spring gets no velocity"). That is another end, not
// another course to the same end: the port's sheet leaves while the original's stays, and
// nothing of the two series can be compared.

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
        // The open sheet is dragged down by less than its half and let go on the way back
        // up: it goes on up and is open.
        bottomSheetScene("swipe_up_above_half", gesture = swipeUpAboveHalf) {
            Sheet(hide = false)
        },
        // The open sheet is thrown down by a fling of 64 ms: it goes on down and is hidden.
        bottomSheetScene("fling_down_short", gesture = flingDownShort) { Sheet(hide = false) },
        // A swipe upwards on the open sheet moves nothing.
        bottomSheetScene("swipe_up_rest", gesture = swipeUp, still = true) {
            Sheet(hide = false)
        },
    )
