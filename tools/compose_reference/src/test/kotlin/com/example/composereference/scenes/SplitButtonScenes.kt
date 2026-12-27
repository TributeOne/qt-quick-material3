// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.RowScope
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.size
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.material3.SplitButtonDefaults
import androidx.compose.material3.SplitButtonLayout
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawWithContent
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.layout.LayoutCoordinates
import androidx.compose.ui.layout.onGloballyPositioned
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.toSize
import com.example.composereference.Gesture
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.SceneState
import com.example.composereference.gesture

// What a slit at the inner end of the button that is followed shows of its container: its
// height says how round the two inner corners are (CornerSlit.kt). The inner end of the
// leading button is its end, that of the trailing button its start.
private val corner = Part("corner", Color(0xFFFF00FF))

// A block of the icon's size in the place of the trailing button's icon, which is no block
// of one color: where the content of the trailing button stands.
private val icon = Part("icon", Color(0xFF00FFFF))

// The container of the button that is not followed. No mix of this color and white is
// close to a marker, as the antialiased edge of a color of the theme can be
// (ButtonGroupScenes.kt).
private val beside = Color(0xFF00FF00)

private const val LEADING = "leading"
private const val TRAILING = "trailing"

// Where the block of the trailing button's icon is, for drawing it once more over the
// cover of the slit.
private class IconPlace {
    var button: LayoutCoordinates? = null
    var icon: LayoutCoordinates? = null

    // Counts the times the block was placed: what draws by the block's place reads it.
    var placed by mutableIntStateOf(0)
}

// Draws the block of the icon once more, over everything else of the button, at the place
// the button's content has in this frame. The cover of the slit lies over all that the
// button draws (CornerSlit.kt), its content too, and the block is that content: the original
// moves the content of its trailing button by the optical offset of its shape, and a block
// that is to follow that has to be it. The shape is the animated one, so the offset is that
// of internal/AnimatedShape.kt:140-151, which HorizontalCenterOptically.kt:83-85 keeps
// within the paddings, rounds to whole device pixels and places the content by
// (SplitButton.kt:805-813, 931-939).
//
// It comes before cornerSlit in the chain, so it draws after the cover. The place is read
// while drawing, from the coordinates of the two after this frame's layout; the count is
// read beside it, so that a block that is placed elsewhere is drawn anew.
private fun Modifier.iconOver(place: IconPlace, color: Color): Modifier =
    onGloballyPositioned { place.button = it }
        .drawWithContent {
            drawContent()
            place.placed
            val button = place.button
            val block = place.icon
            if (button != null && block != null && button.isAttached && block.isAttached) {
                drawRect(
                    color = color,
                    topLeft = button.localPositionOf(block, Offset.Zero),
                    size = block.size.toSize(),
                )
            }
        }

// A split button in the middle of the box: the original's SplitButtonLayout with the leading
// and the trailing button of SplitButtonDefaults, both of the height `height` with the
// shapes, the paddings and the icon size the original has for that height (SplitButton.kt:
// 120-201, 509-650, 681-729, 761-962). The leading button has no content and the trailing
// one a box of its icon's size, so both are as wide as the port's with an icon in the
// trailing button and no label: 48 and 48 at the height 40, 96 and 96 at the height 96
// (SplitButton.kt:397, 418; the paddings and the icon of the size).
//
// One of the two is followed. Its container has the marker color of the corner in every
// state and is covered but for a slit at its inner end; the other has one color of its
// own.
// - `followTrailing` false: the leading button, with the slit at its end.
// - `followTrailing` true: the trailing button, with the slit at its start, and the block
//   in the place of its icon, drawn over the cover (iconOver). The content color of the
//   button is the corner's marker too: the checked button draws a layer of its content
//   color at 0.1 over itself (SplitButton.kt:421, 902-911), which then leaves what the slit
//   shows in one color.
//
// Not covered by these scenes: the trailing button in the large size (its icon of 38, its
// padding of 29 and its checked shape at a height of 96), the sizes XS, M and XL, and the
// widths of the two buttons, which the scenes of the leading button do not check.
//
// `checked`: null for a trailing button that cannot be checked, the original's one with
// onClick (SplitButton.kt:762); else whether the original's one with checked and
// onCheckedChange (SplitButton.kt:873) is checked.
@Composable
private fun MarkedSplitButton(
    modifier: Modifier,
    height: Dp,
    followTrailing: Boolean,
    checked: Boolean? = null,
    onCheckedChange: (Boolean) -> Unit = {},
) {
    val place = remember { IconPlace() }
    val iconSize = SplitButtonDefaults.trailingButtonIconSizeFor(height)
    val trailingModifier =
        (if (followTrailing) Modifier.iconOver(place, icon.color).cornerSlit(atEnd = false)
            else Modifier)
            .heightIn(height)
            .testTag(TRAILING)
    val trailingColors =
        if (followTrailing) {
            ButtonDefaults.buttonColors(containerColor = corner.color, contentColor = corner.color)
        } else {
            ButtonDefaults.buttonColors(containerColor = beside)
        }
    val trailingContent: @Composable RowScope.() -> Unit = {
        Box(
            Modifier.size(iconSize).onGloballyPositioned {
                place.icon = it
                place.placed++
            }
        )
    }
    SplitButtonLayout(
        leadingButton = {
            SplitButtonDefaults.LeadingButton(
                onClick = {},
                modifier =
                    (if (followTrailing) Modifier else Modifier.cornerSlit(atEnd = true))
                        .heightIn(height)
                        .testTag(LEADING),
                shapes = SplitButtonDefaults.leadingButtonShapesFor(height),
                colors =
                    ButtonDefaults.buttonColors(
                        containerColor = if (followTrailing) beside else corner.color
                    ),
                contentPadding = SplitButtonDefaults.leadingButtonContentPaddingFor(height),
            ) {}
        },
        trailingButton = {
            if (checked == null) {
                SplitButtonDefaults.TrailingButton(
                    onClick = {},
                    modifier = trailingModifier,
                    shapes = SplitButtonDefaults.trailingButtonShapesFor(height),
                    colors = trailingColors,
                    contentPadding = SplitButtonDefaults.trailingButtonContentPaddingFor(height),
                    content = trailingContent,
                )
            } else {
                SplitButtonDefaults.TrailingButton(
                    checked = checked,
                    onCheckedChange = onCheckedChange,
                    modifier = trailingModifier,
                    shapes = SplitButtonDefaults.trailingButtonShapesFor(height),
                    colors = trailingColors,
                    contentPadding = SplitButtonDefaults.trailingButtonContentPaddingFor(height),
                    content = trailingContent,
                )
            }
        },
        modifier = modifier,
    )
}

// A pressed button without its ripple, which the platform moves by its own clock and not
// by the test's: with it a track could not be written twice alike (ButtonGroupScenes.kt,
// WithoutRipple, has the numbers).
@Composable
private fun WithoutRipple(content: @Composable () -> Unit) {
    CompositionLocalProvider(LocalRippleConfiguration provides null, content = content)
}

// Puts a finger down on the middle of the button with that tag and leaves it there.
private fun press(tag: String): ComposeUiTest.(SceneState) -> Unit = {
    onNodeWithTag(tag).performTouchInput { down(center) }
}

// The split button of the height 40 is 98 wide, two buttons of 48 and the space of 2
// (SplitButton.kt:212), and stands at 71 to 169 of the 240: its trailing button at 121 to
// 169, from 20 to 60 with a layout that is 48 high (SplitButton.kt:145). Both gestures are
// a finger that goes down at (145, 40), in the middle of the trailing button, rests, and is
// lifted one pixel beside it: no point is repeated, and the finger stays inside the button
// and inside the distance it may move before a touch is no tap any more.
//
// The default effects spring of the motion schemes, which moves the shapes
// (SplitButton.kt:697, 777, 889), has a damping ratio of 1 and a stiffness of 1600 in both
// schemes (tokens/ExpressiveMotionTokens.kt:24-25, tokens/StandardMotionTokens.kt:22-23).
// From 0 to 1 without a velocity it is at
//   x(t) = 1 - (1 + w t) e^(-w t),   w = sqrt(1600) = 40 a second
// which in steps of 16 ms from its start on is 0.135, 0.366, 0.572, 0.725, 0.829.
//
// When that spring begins after the touch-down is not the same on the two sides
// (ButtonGroupScenes.kt has the lines for a toggle button, whose shape is moved the same
// way): the original's begins with the second frame after the touch-down, since whether
// the button is pressed is a state of the composition (SplitButton.kt:778, 890) and the
// effect that the new shape starts animates from its first frame on
// (internal/AnimatedShape.kt:180, 118-119); the port's begins with the touch-down itself
// (its splitbuttonshape.cpp, follow()).

// A tap that is lifted 16 ms after the touch-down, one frame: the original's shape has
// then not begun to move, and the port's is at 0.135 of its way to the pressed shape. So
// short a tap keeps the first picture near the rest on both sides.
private val shortTap = gesture(Triple(0, 145, 40), Triple(16, 146, 40))

// A press that is lifted after 64 ms, in the middle of the way to the pressed shape: the
// original's shape has then begun 32 ms ago and is at 0.366, the port's is at 0.725.
// Neither is at its end, which this spring comes to without going beyond it. A shorter
// press would let the original's shape go nowhere: after 32 ms it has not begun.
private val midPress = gesture(Triple(0, 145, 40), Triple(64, 146, 40))

private fun splitButtonScene(
    name: String,
    height: Dp = SplitButtonDefaults.SmallContainerHeight,
    followTrailing: Boolean,
    trigger: (ComposeUiTest.(SceneState) -> Unit)? = null,
    gesture: Gesture? = null,
    button: @Composable (Modifier, SceneState) -> Unit = { modifier, _ ->
        MarkedSplitButton(modifier, height, followTrailing)
    },
) =
    Scene(
        id = "split_button/$name",
        widthDp = 240,
        // the large button is 96 high
        heightDp = if (height > SplitButtonDefaults.MediumContainerHeight) 120 else 80,
        // a scene with a gesture has pictures 16 ms apart, the others 8 ms
        durationMs = if (gesture != null) 608 else 600,
        parts = if (followTrailing) listOf(corner, icon) else listOf(corner),
        trigger = trigger,
        gesture = gesture,
    ) { state ->
        WithoutRipple { button(Modifier.align(Alignment.Center), state) }
    }

val splitButtonScenes =
    listOf(
        // The inner corners of the leading button go from 4 to 12 (SplitButton.kt:227-228,
        // 248-253; tokens/SplitButtonSmallTokens.kt:34, 36).
        splitButtonScene("press_leading_small", followTrailing = false, trigger = press(LEADING)),
        // From 8 to 20 (SplitButton.kt:233-234, 262-267; tokens/SplitButtonLargeTokens.kt:
        // 34, 36), in a button that is 96 high.
        splitButtonScene(
            "press_leading_large",
            height = SplitButtonDefaults.LargeContainerHeight,
            followTrailing = false,
            trigger = press(LEADING),
        ),
        // The inner corners of the trailing button go from 4 to 12, and its content is
        // moved towards the start by less: by 0.11 of what the mean corner of the start
        // side is smaller than that of the end side, which is full, 20
        // (internal/AnimatedShape.kt:140-151; HorizontalCenterOptically.kt:83-85, 93).
        // That is 1.76 at rest and 0.88 pressed, which the original rounds to whole device
        // pixels: 5 and 3 of them at the pixel ratio 3.
        splitButtonScene("press_trailing", followTrailing = true, trigger = press(TRAILING)),
        // The click checks the trailing button, which is a third shape, full corners all
        // round: the original begins anew from the shape that is shown, at rest
        // (internal/AnimatedShape.kt:96-119), and the content goes to the middle.
        splitButtonScene("tap_check", followTrailing = true, gesture = shortTap) { modifier, _ ->
            var checked by remember { mutableStateOf(false) }
            MarkedSplitButton(
                modifier,
                SplitButtonDefaults.SmallContainerHeight,
                followTrailing = true,
                checked = checked,
                onCheckedChange = { checked = it },
            )
        },
        // The checked trailing button is unchecked by its state: the way back, from full
        // corners to the inner ones of 4 and from the middle to the offset of rest.
        splitButtonScene("uncheck", followTrailing = true) { modifier, state ->
            MarkedSplitButton(
                modifier,
                SplitButtonDefaults.SmallContainerHeight,
                followTrailing = true,
                checked = !state.triggered,
            )
        },
        // The trailing button, which cannot be checked, is let go in the middle of the
        // press: its shape goes back to the one it came from. The original means to turn
        // it round with its velocity (internal/AnimatedShape.kt:84-95) and turns it round
        // at rest (ButtonGroupScenes.kt, connected_release_mid_press, has the lines).
        splitButtonScene("release_mid_press", followTrailing = true, gesture = midPress),
    )
