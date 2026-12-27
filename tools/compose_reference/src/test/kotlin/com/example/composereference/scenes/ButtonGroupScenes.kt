// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.PressInteraction
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.layout.widthIn
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.ButtonGroup
import androidx.compose.material3.ButtonGroupDefaults
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.IconButtonDefaults
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.material3.ToggleButton
import androidx.compose.material3.ToggleButtonDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.layout.onSizeChanged
import androidx.compose.ui.platform.LocalDensity
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.ComposeUiTest
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performTouchInput
import androidx.compose.ui.unit.dp
import com.example.composereference.Gesture
import com.example.composereference.Part
import com.example.composereference.Scene
import com.example.composereference.SceneState
import com.example.composereference.gesture

// The containers of the three buttons of a standard group.
private val first = Part("first", Color(0xFFFF00FF))
private val second = Part("second", Color(0xFF00FFFF))
private val third = Part("third", Color(0xFFFFFF00))

// What a slit at the inner end of the leading button of a connected group shows of its
// container: its height says how round the two inner corners are (CornerSlit.kt).
private val corner = Part("corner", Color(0xFFFF00FF))

// The containers of the other two buttons of a connected group, which are no parts. The
// antialiased edge of a button in a color of the theme, a mix of that color and white, can
// be closer than a half to the marker and would count as the part (the port's primary is
// such a color). No mix of this one and white is: its green is that of white.
private val beside = Color(0xFF00FF00)

// The container of the overflow indicator.
private val indicator = Part("indicator", Color(0xFF00FFFF))

// The widths of the buttons of the standard group. The group's measure rounds a growth to
// whole device pixels (compose material3 1.5.0, ButtonGroup.kt:732, 748, 760), which the
// port does not (its docs/components.md, "Button group", "Otherwise than in Compose"). With
// these widths the growths at rest are whole numbers on both sides: 0.15 of 60 is 9 for
// the first button, and half of 0.15 of 80, 6, on each side of the middle one
// (ButtonGroup.kt:186, 725-731, 743-747). Each neighbor may give 24, the padding at the
// end of the origin's button (ButtonGroup.kt:1046-1056, Button.kt:923-929), so none of
// these growths is cut. No button is ever narrower than 48, the smallest touch target: a
// narrower one is laid out 48 wide on the middle of its place, which is rounded to a whole
// device pixel, so its container would step by half a pixel to and fro while it shrinks.
// With their two spaces of 12 (tokens/ButtonGroupSmallTokens.kt:24-25) the buttons are
// 224 wide.
private val widths = listOf(60, 80, 60)

// The width of each button of the connected group: three of them and two spaces of 2
// (tokens/ConnectedButtonGroupSmallTokens.kt:25-26) are 220.
private const val CONNECTED_WIDTH = 72

private const val FIRST = "first"
private const val SECOND = "second"

// For the scene that presses again: the first button counts as grown from this width on,
// and is pressed again in the frame in which it is narrower than the second number
// afterwards. Grown, it rests at 69. On its way back from there the fast spatial spring
// has it, in steps of 16 ms, at
//   expressive  68.24  66.51  64.50  62.63
//   standard    67.87  65.81  63.87  62.39
// (60 + 9 (1 - x(t)), x(t) as below), which the original shows in whole device pixels. So
// with both schemes the frame is the third of the way back, 48 ms into it, with 0.47 or
// more to either side of the number.
private const val GROWN = 68.5f
private const val PRESS_AGAIN_BELOW = 65.2f

// A standard group of three buttons in the middle of the box, each with a width of its
// own and no content, its container in its marker color.
//
// The buttons are the scope's customItem with Modifier.animateWidth, a Button with its own
// interaction source (ButtonGroup.kt:837, 904-907): the scope's clickableItem takes a text
// and no width (ButtonGroup.kt:870-876), and a text is no block of one color. A button of
// animateWidth without a limit of its own gives its neighbors the same 24 as a button of
// clickableItem (ButtonGroup.kt:1046-1056, 1087-1094).
//
// With `pressesAgain` the first button is pressed a second time by the scene itself, once:
// in the frame in which it is narrower than PRESS_AGAIN_BELOW after it was GROWN wide, so
// on its way back. The press is a PressInteraction on the button's interaction source,
// which is all the group's EnlargeOnPressNode knows of a finger (ButtonGroup.kt:1020-1031).
//
// Not compared by these scenes: the colors, the ripple, which is off, and the shape of a
// button. What is followed is where the three containers are and how wide.
// Not covered: a child with a weight, a mirrored layout, a growth that a neighbor's
// compression limit cuts, and the menu of what does not fit.
@Composable
private fun StandardGroup(modifier: Modifier, pressesAgain: Boolean = false) {
    ButtonGroup(
        overflowIndicator = { ButtonGroupDefaults.OverflowIndicator(it) },
        modifier = modifier,
    ) {
        listOf(first, second, third).forEachIndexed { index, part ->
            customItem(
                buttonGroupContent = {
                    val interactionSource = remember { MutableInteractionSource() }
                    val again =
                        if (pressesAgain && index == 0) {
                            val grown = with(LocalDensity.current) { GROWN.dp.toPx() }
                            val below = with(LocalDensity.current) { PRESS_AGAIN_BELOW.dp.toPx() }
                            // 0: not grown yet, 1: grown, 2: pressed again
                            val stage = remember { intArrayOf(0) }
                            Modifier.onSizeChanged { size ->
                                if (stage[0] == 0 && size.width >= grown) {
                                    stage[0] = 1
                                } else if (stage[0] == 1 && size.width < below) {
                                    stage[0] = 2
                                    interactionSource.tryEmit(PressInteraction.Press(Offset.Zero))
                                }
                            }
                        } else {
                            Modifier
                        }
                    Button(
                        onClick = {},
                        modifier =
                            Modifier.animateWidth(interactionSource)
                                .width(widths[index].dp)
                                .then(again)
                                .testTag(part.name),
                        colors = ButtonDefaults.buttonColors(containerColor = part.color),
                        interactionSource = interactionSource,
                    ) {}
                },
                menuContent = {},
            )
        }
    }
}

// A connected group of three toggle buttons in the middle of the box, each
// CONNECTED_WIDTH wide and without content. The leading one has its marker color in every
// state and is covered but for a slit at its inner end; the other two have one color of
// their own in every state. With `selects` a click on the leading button checks it;
// without, nothing is ever checked.
//
// The group is a ButtonGroup with the space of a connected one, and its buttons are
// ToggleButtons with the shapes of their places, as the samples the origin names for a
// connected group make it (ButtonGroup.kt:106-113, 189-193, 196-275). They are customItems
// without animateWidth and do not grow when they are pressed.
//
// Not compared by these scenes: the colors and the ripple, which is off. What is followed
// is the height of the slit, which says how round the two inner corners of the leading
// button are.
// Not covered: the shapes of the middle and of the trailing button, the outer corners of
// the leading one, a mirrored layout, a group of which a button is checked at first, and a
// connected group whose children grow.
@Composable
private fun ConnectedGroup(modifier: Modifier, selects: Boolean) {
    var checked by remember { mutableStateOf(false) }
    ButtonGroup(
        overflowIndicator = { ButtonGroupDefaults.OverflowIndicator(it) },
        modifier = modifier,
        horizontalArrangement = Arrangement.spacedBy(ButtonGroupDefaults.ConnectedSpaceBetween),
    ) {
        customItem(
            buttonGroupContent = {
                ToggleButton(
                    checked = checked,
                    onCheckedChange = { if (selects) checked = it },
                    modifier =
                        Modifier.cornerSlit(atEnd = true)
                            .width(CONNECTED_WIDTH.dp)
                            .testTag(FIRST),
                    shapes = ButtonGroupDefaults.connectedLeadingButtonShapes(),
                    colors =
                        ToggleButtonDefaults.colors(
                            containerColor = corner.color,
                            checkedContainerColor = corner.color,
                        ),
                ) {}
            },
            menuContent = {},
        )
        customItem(
            buttonGroupContent = {
                ToggleButton(
                    checked = false,
                    onCheckedChange = {},
                    modifier = Modifier.width(CONNECTED_WIDTH.dp),
                    shapes = ButtonGroupDefaults.connectedMiddleButtonShapes(),
                    colors = besideColors(),
                ) {}
            },
            menuContent = {},
        )
        customItem(
            buttonGroupContent = {
                ToggleButton(
                    checked = false,
                    onCheckedChange = {},
                    modifier = Modifier.width(CONNECTED_WIDTH.dp),
                    shapes = ButtonGroupDefaults.connectedTrailingButtonShapes(),
                    colors = besideColors(),
                ) {}
            },
            menuContent = {},
        )
    }
}

@Composable
private fun besideColors() =
    ToggleButtonDefaults.colors(containerColor = beside, checkedContainerColor = beside)

// A pressed button without its ripple. The ripple is drawn by the platform, which moves it
// by its own clock and not by the test's: with it the edges of a pressed container come
// out up to 0.02 elsewhere from run to run, so a track could not be written twice alike.
// It is a layer of the content's color over the container and changes neither its place
// nor its shape, which is what these scenes follow.
@Composable
private fun WithoutRipple(content: @Composable () -> Unit) {
    CompositionLocalProvider(LocalRippleConfiguration provides null, content = content)
}

// Puts a finger down on the middle of the button with that tag and leaves it there.
private fun press(tag: String): ComposeUiTest.(SceneState) -> Unit = {
    onNodeWithTag(tag).performTouchInput { down(center) }
}

// The first button of the standard group stands at 8 to 68 and the leading button of the
// connected group at 10 to 82, both from 16 to 64 with their touch targets. Every gesture
// is a finger that goes down at (43, 40), inside both, rests, and is lifted one pixel
// beside it: no point is repeated, and the finger stays inside the button and inside the
// distance it may move before a touch is no tap any more.
//
// The fast spatial spring of the motion schemes, which moves the widths and the shapes
// (ButtonGroup.kt:138, ToggleButton.kt:176), from 0 to 1 without a velocity:
//   x(t) = 1 - e^(-z w t) (cos(wd t) + z w / wd sin(wd t)),
//   w = sqrt(stiffness), wd = w sqrt(1 - z^2), z the damping ratio
// with z = 0.6 and a stiffness of 800 in the expressive scheme and 0.9 and 1400 in the
// standard one (tokens/ExpressiveMotionTokens.kt:26-27, tokens/StandardMotionTokens.kt:
// 24-25). In steps of 16 ms from its start on it is at
//   expressive  0.085  0.276  0.500  0.708  0.874
//   standard    0.126  0.355  0.570  0.735  0.848
// and passes 0.75 after 67.7 ms and 65.8 ms.
//
// When a spring begins after the touch-down is not the same on the two sides, and these
// gestures are chosen with both in mind:
// - The original's growth begins with the first frame after the touch-down: the press
//   reaches EnlargeOnPressNode at once (ButtonGroup.kt:1020-1034), and an animation counts
//   its time from its first frame (compose animation core 1.12.0, SuspendAnimation.kt:
//   229-239). Its shape begins one frame later still: whether the button is pressed is a
//   state of the composition (ToggleButton.kt:177), the frame after the touch-down
//   composes anew with it, and the effect that this starts animates (internal/
//   AnimatedShape.kt:180, 118-119), from its first frame on.
// - The port's springs begin with the touch-down itself (its buttongrouplayout.cpp,
//   follow()).

// A tap that is lifted 16 ms after the touch-down, one frame: the growth has then just
// begun on the original's side, at 0, and is at 0.085 or 0.126 on the port's, long before
// the three quarters on both. So short a tap also keeps the comparison on the values: a
// width that began well on its way and ends at rest would have a way of a few pixels and
// a swing of several times that, and its course would be judged as a share of that way
// (README.md, "Limits", "A short way with a wide swing").
private val shortTap = gesture(Triple(0, 43, 40), Triple(16, 44, 40))

// A press that is lifted after 64 ms, in the middle of the way to the pressed shape: the
// original's shape has then begun 32 ms ago and is at 0.276 or 0.355, and it goes on for
// the one frame in which the composition learns of the lift, to 0.500 or 0.570; the
// port's is at 0.708 or 0.735 and turns at once. Both are well on their way and neither
// is beyond its end, which the expressive spring passes after about 100 ms. A shorter one
// would let the original's shape go nowhere: after 32 ms it has not begun.
private val midPress = gesture(Triple(0, 43, 40), Triple(64, 44, 40))

// A press that is held for 640 ms: until the growth rests, by the rule of either side.
// - The original's spring is over when it is nearer than 0.01 to its end (compose
//   animation core 1.12.0: a spring spec without a threshold of its own has
//   Spring.DefaultDisplacementThreshold, VectorizedAnimationSpec.kt:839, 861). The
//   envelope of the swing, e^(-z w t) / sqrt(1 - z^2), is below that after 284.5 ms
//   (expressive) and 161.4 ms (standard), and the spring begins one frame, 16 ms, after
//   the touch-down.
// - The port's is done when it is nearer than 0.001 to its end and slower than 0.001 a
//   second (its src/material3/spring/springsimulation.h, tolerance, and isDone()). The
//   envelope of the velocity, w e^(-z w t) / sqrt(1 - z^2), is below that after 617.1 ms
//   (expressive) and 337.4 ms (standard).
// 640 is the next whole frame after the longest of these, and one more.
private val longPress = gesture(Triple(0, 43, 40), Triple(640, 44, 40))

private fun standardScene(
    name: String,
    trigger: (ComposeUiTest.(SceneState) -> Unit)? = null,
    gesture: Gesture? = null,
    endsChanged: Boolean = true,
    pressesAgain: Boolean = false,
) =
    Scene(
        id = "button_group/$name",
        widthDp = 240,
        heightDp = 80,
        // a scene with a gesture has pictures 16 ms apart, the others 8 ms
        durationMs = if (gesture != null) 608 else 600,
        parts = listOf(first, second, third),
        endsChanged = endsChanged,
        trigger = trigger,
        gesture = gesture,
    ) {
        WithoutRipple { StandardGroup(Modifier.align(Alignment.Center), pressesAgain) }
    }

private fun connectedScene(
    name: String,
    selects: Boolean,
    trigger: (ComposeUiTest.(SceneState) -> Unit)? = null,
    gesture: Gesture? = null,
) =
    Scene(
        id = "button_group/$name",
        widthDp = 240,
        heightDp = 80,
        durationMs = if (gesture != null) 608 else 600,
        parts = listOf(corner),
        trigger = trigger,
        gesture = gesture,
    ) {
        WithoutRipple { ConnectedGroup(Modifier.align(Alignment.Center), selects) }
    }

// A group that may be 132 wide and has three buttons of 80. The indicator takes 48 of the
// width first, the first button fits into the 84 that are left and the second does not
// (ButtonGroup.kt:692-705). The group then needs the indicator's 48, the button's 80 and
// the space of 12 after the button, 140 (ButtonGroup.kt:699-709, 783), 8 more than it may
// have. Nothing moves: the scene is the place of the first button and of the indicator.
//
// Where the original puts them, from the left edge of the 132:
// - A layout that is wider than it may be lies on the middle of what it was given (compose
//   ui 1.12.0, layout/Placeable.kt:78-87): the row begins at (132 - 140) / 2 = -4, and the
//   first button's container is from -4 to 76.
// - The indicator is measured with a largest width of what is left and its own, -8 + 48
//   = 40 (ButtonGroup.kt:704, 711-713), and stands after the button and its space, at 92
//   of the row (ButtonGroup.kt:709, 807). Its touch target of 48 is laid on the middle of
//   those 40, so its container of 40 is from 92 to 132 of the row: 88 to 128.
//
// The width is a largest one, widthIn, and not Modifier.width: with a smallest width above
// those 40 the original's measure fails ("maxWidth must be >= than minWidth", thrown from
// ButtonGroup.kt:712), which is so for every group of a fixed width whose space before the
// indicator does not fit.
//
// Not covered: the menu of the indicator and its entries, a group of which no button
// fits, a mirrored layout, and children with a weight.
private val overflowScene =
    Scene(
        id = "button_group/overflow",
        widthDp = 240,
        heightDp = 80,
        durationMs = 96,
        parts = listOf(first, indicator),
        still = true,
    ) {
        ButtonGroup(
            overflowIndicator = {
                ButtonGroupDefaults.OverflowIndicator(
                    it,
                    colors =
                        IconButtonDefaults.filledIconButtonColors(
                            containerColor = indicator.color,
                            contentColor = indicator.color,
                        ),
                )
            },
            modifier = Modifier.align(Alignment.Center).widthIn(max = 132.dp),
        ) {
            repeat(3) { index ->
                customItem(
                    buttonGroupContent = {
                        val interactionSource = remember { MutableInteractionSource() }
                        val color = if (index == 0) first.color else Color.Unspecified
                        Button(
                            onClick = {},
                            modifier = Modifier.animateWidth(interactionSource).width(80.dp),
                            colors = ButtonDefaults.buttonColors(containerColor = color),
                            interactionSource = interactionSource,
                        ) {}
                    },
                    menuContent = {},
                )
            }
        }
    }

val buttonGroupScenes =
    listOf(
        standardScene("press_first", trigger = press(FIRST)),
        standardScene("press_middle", trigger = press(SECOND)),
        // On the original's side the growth has not begun when the finger is lifted: the
        // first picture is the group at rest, as the last one is.
        standardScene("tap_short", gesture = shortTap, endsChanged = false),
        standardScene("release_from_rest", gesture = longPress),
        // As release_from_rest, and the first button is pressed again on its way back, at
        // a width of 64.50 (expressive) or 63.87 (standard), 48 ms into the way back, where
        // it is going back at 124.7 or 108.2 a second. The pictures begin with the lift, a
        // few before the second press; the first one and the last one show the button
        // grown. What the renewed growth begins with is read from the width in the
        // pictures after the one of the press, 16 ms apart:
        //                                     expressive             standard
        //   from rest                         64.88  65.74  66.75    64.51  65.69  66.79
        //   with the way back's velocity      63.40  63.62  64.59    63.52  64.56  65.86
        // From rest the button is wider at once; with the velocity it goes on shrinking
        // first, by 1.10 or 0.35. The second button has what is left of 140.
        //
        // The original begins from rest, and one frame later: the way back runs in the
        // block of collectLatest (ButtonGroup.kt:1035-1037), which is cancelled, and
        // waited for, before the block of the new press runs. A cancelled animation
        // leaves its Animatable without a velocity and without the time of its last
        // frame (compose animation core 1.12.0, Animatable.kt:324-326, 354-358), so the
        // growth that the new block launches (ButtonGroup.kt:1034) has no velocity and
        // counts its time from its own first frame: the picture after the press shows
        // the width of the press once more, and the numbers of the first line follow.
        // A release during the growth is the other case: there the growth goes on beside
        // the block that waits (ButtonGroup.kt:1034, a launch of its own), and the way
        // back that takes over keeps its velocity (tap_short).
        standardScene(
            "press_again_on_the_way_back",
            gesture = longPress,
            endsChanged = false,
            pressesAgain = true,
        ),
        connectedScene("connected_press_leading", selects = false, trigger = press(FIRST)),
        // The click checks the button, which is a third shape: the original begins anew
        // from the shape that is shown, at rest (internal/AnimatedShape.kt:96-119).
        connectedScene("connected_tap_select", selects = true, gesture = midPress),
        // Nothing is checked: the shape goes back to the one it came from. The original
        // means to turn it round with its velocity (internal/AnimatedShape.kt:84-95) and
        // turns it round at rest: the effect that moved it to the pressed shape is
        // cancelled when the shape changes (internal/AnimatedShape.kt:180), a cancelled
        // animation leaves its Animatable without a velocity (compose animation core
        // 1.12.0, Animatable.kt:324-326, 354-357), and the new effect reads the velocity
        // after that.
        connectedScene("connected_release_mid_press", selects = false, gesture = midPress),
        overflowScene,
    )
