// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.FloatingActionButtonMenu
import androidx.compose.material3.FloatingActionButtonMenuItem
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.material3.ToggleFloatingActionButton
import androidx.compose.material3.ToggleFloatingActionButtonDefaults
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.drawBehind
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalLayoutDirection
import androidx.compose.ui.unit.Dp
import androidx.compose.ui.unit.LayoutDirection
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// ---------------------------------------------------------------------------------------
// The toggle floating action button (FloatingActionButtonMenu.kt:444-575).
// ---------------------------------------------------------------------------------------

// The container of the first of the two buttons of a toggle scene: where it is and how
// large.
private val container = Part("container", Color(0xFFFF00FF))

// A block in the place of that button's icon, with the size of ToggleFloatingActionButton-
// Defaults.animateIcon (FloatingActionButtonMenu.kt:637-655).
private val icon = Part("icon", Color(0xFF00FFFF))

// What a slit at the end of the second button's container shows of it: its height is the
// container's less what its two corners at that end take (CornerSlit.kt has the formula).
// With the container's height beside it, from the first button, it says how round the
// corners are.
private val corner = Part("corner", Color(0xFFFFFF00))

// The slit is CORNER_SLIT_DP wide, as that of Modifier.cornerSlit. By the formula of
// CornerSlit.kt it shows 34.19 of the unchecked baseline button, 51.43 of the medium one,
// 53.56 of the large one and 13.56 of every checked one, a circle of 56. At the end of a
// circle the arc is steepest: that height changes by 8.0 for each dp across the arc
// (2 (r - d) / sqrt(2 r d - d d) with r = 28 and d = 5/6, the middle of the slit's last
// device pixel), so what the two sides' renderers do with the edge shows as a height
// here more than in the slits of the other scenes (README.md, "Limits" and "Open").

// The three sizes of the button: the container, its corners and its icon as functions of
// the checked progress (FloatingActionButtonMenu.kt:586-626, 713-734). Each goes to a
// container of 56 with corners of 28 and an icon of 20.
private class ToggleSize(
    val name: String,
    // FabInitialSize, FabMediumInitialSize, FabLargeInitialSize, for the place in the scene
    val initial: Int,
    val container: (Float) -> Dp,
    val cornerRadius: (Float) -> Dp,
    val icon: (Float) -> Dp,
)

private val toggleSizes =
    listOf(
        ToggleSize(
            "baseline",
            56,
            ToggleFloatingActionButtonDefaults.containerSize(),
            ToggleFloatingActionButtonDefaults.containerCornerRadius(),
            ToggleFloatingActionButtonDefaults.iconSize(),
        ),
        ToggleSize(
            "medium",
            80,
            ToggleFloatingActionButtonDefaults.containerSizeMedium(),
            ToggleFloatingActionButtonDefaults.containerCornerRadiusMedium(),
            ToggleFloatingActionButtonDefaults.iconSizeMedium(),
        ),
        ToggleSize(
            "large",
            96,
            ToggleFloatingActionButtonDefaults.containerSizeLarge(),
            ToggleFloatingActionButtonDefaults.containerCornerRadiusLarge(),
            ToggleFloatingActionButtonDefaults.iconSizeLarge(),
        ),
    )

// One toggle button. Its container has one color in every state: the original mixes two by
// the progress (FloatingActionButtonMenu.kt:580-584).
// - `slit` false: the container in its marker color, and in the place of the icon a block
//   that Modifier.animateIcon sizes and tints, in the icon's marker color in every state.
// - `slit` true: the container in the corner's marker color, covered but for a slit of
//   CORNER_SLIT_DP at its end, as Modifier.cornerSlit leaves one. The cover is drawn by
//   the button's content here, and not by that modifier: the modifier of the button is
//   given the size of the control at most, while the container that the progress makes
//   larger than the control lies over the control's edges on all sides (compose ui
//   1.12.0: layout/Placeable.kt:76-89), so a cover of the modifier's size would leave a
//   rim of the container free. The content knows the container's size, the same function
//   of the same progress (FloatingActionButtonMenu.kt:556, 568-569), and where it stands
//   in it: a content without a size is placed at half of the container's side, cut to a
//   whole device pixel (:558-561). From there it draws white over everything left of the
//   slit.
//
// The shadow is the original's (FloatingActionButtonMenu.kt:537), which has no parameter
// for it. Over white a shadow is far from every marker.
@Composable
private fun MarkedToggle(variant: ToggleSize, checked: Boolean, slit: Boolean) {
    ToggleFloatingActionButton(
        checked = checked,
        onCheckedChange = {},
        containerColor = { if (slit) corner.color else container.color },
        containerSize = variant.container,
        containerCornerRadius = variant.cornerRadius,
    ) {
        if (slit) {
            Box(
                Modifier.size(0.dp).drawBehind {
                    val side = variant.container(checkedProgress).roundToPx()
                    val from = -(side / 2).toFloat()
                    val beyond = side.toFloat()
                    drawRect(
                        color = Color.White,
                        topLeft = Offset(from - beyond, from - beyond),
                        size = Size(beyond + side - CORNER_SLIT_DP.dp.toPx(), 3 * beyond),
                    )
                }
            )
        } else {
            Box(
                with(ToggleFloatingActionButtonDefaults) {
                        Modifier.animateIcon(
                            checkedProgress = { checkedProgress },
                            color = { icon.color },
                            size = variant.icon,
                        )
                    }
                    .background(Color.Black)
            )
        }
    }
}

// The scene is 240 by 120. Each of the two buttons stands in the middle of one half of it:
// the control, which keeps the size of the unchecked button (FloatingActionButtonMenu.kt:
// 517-518), from (120 - initial) / 2 on in both directions, and the second one 120 further
// right. The container lies at the top and the end of its control (:450).
//
// What moves is the checked progress, by the fast spatial spring of the motion scheme
// (:456-461): a damping ratio of 0.6 and a stiffness of 800 in the expressive scheme, 0.9
// and 1400 in the standard one (tokens/ExpressiveMotionTokens.kt:26-27,
// tokens/StandardMotionTokens.kt:24-25). The first goes beyond its end by
// e^(-0.6 pi / sqrt(1 - 0.36)) = 0.095 of its way, the second by 0.0015. The size, the
// corners and the icon are plain interpolations of the progress (:586-600, 617-620), so
// with the expressive scheme
//   baseline  the container stays 56; its corners go from 16 to 28 and on to 29.1, which
//             a container of 56 cannot show: 28 is its half;
//   medium    the container goes from 80 to 56 and on to 53.7, its corners from 20 to 28
//             and on to 28.8;
//   large     the container goes from 96 to 56 and on to 52.2, its corners stay 28;
// and on the way back the medium container goes on to 82.3 and the large one to 99.8,
// beyond the size of the control.
//
// Not compared by these scenes: the colors, the shadow, the ripple and the icon's change
// at half of the way, which is the app's (:439-440). Not covered: another contentAlignment
// than the default and a mirrored layout.
private fun toggleScene(size: ToggleSize, check: Boolean) =
    Scene(
        id = "fab_menu/toggle_${if (check) "check" else "uncheck"}_${size.name}",
        widthDp = 240,
        heightDp = 120,
        durationMs = 600,
        parts = listOf(container, icon, corner),
    ) { state ->
        val checked = check == state.triggered
        WithoutRipple {
            listOf(false, true).forEach { slit ->
                Box(
                    Modifier.align(Alignment.TopStart)
                        .offset(x = if (slit) 120.dp else 0.dp)
                        .size(120.dp),
                    contentAlignment = Alignment.Center,
                ) {
                    MarkedToggle(size, checked, slit)
                }
            }
        }
    }

// ---------------------------------------------------------------------------------------
// The menu and its items (FloatingActionButtonMenu.kt:115-414).
// ---------------------------------------------------------------------------------------

// The containers of the three items of a menu, from the top: the item at the top is the
// first child and the last to come, the one at the bottom is nearest to the button and the
// first to come (FloatingActionButtonMenu.kt:283).
private val top = Part("top", Color(0xFFFF00FF))
private val middle = Part("middle", Color(0xFF00FFFF))
private val bottom = Part("bottom", Color(0xFFFFFF00))

// All items of a menu in one color: the box around those of them that are found. In the
// scenes of three items it is a second menu, over white, where an item is found while it
// is at least half opaque; in the scenes of six items it is the only menu and lies over
// its tint, where an item is found from the first step of its opacity on. The two scenes
// of a menu at the left have none.
private val column = Part("column", Color(0xFF0000FF))

// The part `column` of menu_collapse_3, which is black there and not blue: with a black
// item on white, the block of `icon` below tells how an item fades.
private val columnOfIcon = Part("column", Color(0xFF000000))

// A block in the place of the icon of the item at the top of the second menu of
// menu_collapse_3, on a black item over white: whether an item fades as one picture.
//
// The original places an item with a layer of its opacity (FloatingActionButtonMenu.kt:
// 374), so at the opacity a the block is a red + (1 - a) white, as close to red as a: it
// is found while a is at least one half, exactly as long as its item is found as a part of
// `column`. A side that fades the item's container and the block each by itself draws
// a red + (1 - a) (a black + (1 - a) white): the black under the block takes white away,
// the color is 1 - (1 - a)^2 close to red, and the block is found down to a = 0.293. The
// opacity of an item that goes is 0.912, 0.741, 0.565, 0.413, 0.294 and 0.205 in the
// first six pictures of its way (MarkedMenu has the spring). So, decided before the
// scene was recorded: as one picture the block is in the first three of them and gone in
// the fourth, with its item; faded by itself it is in the fourth too, and in the fifth by
// 0.002 of closeness. The item is the one at the top, the first to go. It is 54.9 wide or
// more in the first three pictures with both schemes, so the block, 24 to 48 from the
// item's end, is whole there; in the fourth the item is 52.1 wide with the expressive
// scheme and 46.5 with the standard one, where a block that is faded by itself would be
// seen whole, or but for 1.5 of its width.
//
// Black and red are the pair for it: the item's color has to take from white just what
// the block's color has, and no color that is free in this scene does but black.
private val itemIcon = Part("icon", Color(0xFFFF0000))

// A block in the place of the icon of the item at the bottom: where the content of an item
// stands while the item is narrower than it.
private val contentBlock = Part("content", Color(0xFF0000FF))

// What stands in the place of the menu's button, and is no part (ButtonGroupScenes.kt).
private val beside = Color(0xFF00FF00)

// The color behind an item that is followed by itself: just farther than a half from the
// item's marker, so that an item that fades is found from a low opacity on, and the
// measuring takes the background's closeness out again (m3series/measure.py, steps 1 and
// 3; NavigationBarScenes.kt). It is the marker with 128 in the place of each 0: a pixel is
// of the part once that channel is 127, which a renderer that rounds shows from an
// opacity of 1/256 on and one that cuts from 1/128 on.
private fun tint(marker: Color) =
    Color(
        red = maxOf(marker.red, 128 / 255f),
        green = maxOf(marker.green, 128 / 255f),
        blue = maxOf(marker.blue, 128 / 255f),
    )

// How high and wide the block in the place of the menu's button is, and the numbers of
// the menu's layout (FloatingActionButtonMenu.kt:127, 160, 266-280, 737-748;
// tokens/FabMenuBaselineTokens.kt): an item is 56 high, the items are 4 apart and end 8
// above the button, which stands 16 above the menu's bottom, and the menu has 16 at each
// side.
private const val BUTTON = 56
private const val ITEM_HEIGHT = 56
private const val ITEM_SPACING = 4
private const val BUTTON_TO_ITEMS = 8
private const val BUTTON_PADDING_BOTTOM = 16

// How wide the room of a menu is. An item is 72 wide (below) and goes on to 78.8 with the
// expressive scheme; with the 16 at each side the menu is 110.8 wide at most.
private const val ROOM = 120

// A menu whose items have the given colors, from the top, in a room of ROOM by the scene's
// height that begins `left` from the scene's left edge. The menu stands at the bottom of
// its room and at the side its items are aligned to: an app puts it into a corner of its
// page.
//
// - An item has no text and, in the place of its icon, a box of 24, the size of an Icon
//   (Icon.kt:207-219): with the 24 before and after its content it is 72 wide and 56 high
//   (FloatingActionButtonMenu.kt:394-398), as the port's item with an icon and no label.
//   With `contentColor` the box of the item `contentAt`, or of the item at the bottom,
//   has that color.
// - The button is a block of 56 by `buttonHeight` in a color that is no marker: the
//   original takes any composable as its button (:118), and the toggle button, which has
//   scenes of its own, would bring a shadow that the tinted strips take for a part. The
//   block is no part, so where the menu puts its button is compared by no scene.
// - `tinted`: behind every item lies a strip in the tint of its color, as high as the item
//   and 2 more above and below, which is half of the space between two items.
// - `rtl`: the menu and its room are laid out from right to left.
//
// What moves (FloatingActionButtonMenu.kt:205-218, 253-261, 283, 342-343, 355-375,
// 384-393): a count of whole numbers goes to the number of items by the slow effects
// spring (a damping ratio of 1 and a stiffness of 800 in both schemes,
// tokens/ExpressiveMotionTokens.kt:32-33, tokens/StandardMotionTokens.kt:30-31) with a
// visibility threshold of 1, and the item with the index i is shown while
// i >= count - value. From 0 to 3 the spring
//   x(t) = 3 (1 - (1 + w t) e^(-w t)),   w = sqrt(800) = 28.28 a second
// passes 1 after 42.0 ms and is last 1 from its end, at 2, after 80.9 ms: the animation
// ends at its estimated duration, 80 ms, on 3. In steps of 8 ms the count is 1 from 48 ms
// on and 3 from 80 ms on: the item at the bottom comes 48 ms after the count began, the
// two above it together 32 ms later. From 3 to 0 the count is 2 with the first step, at
// 8 ms, 1 from 48 ms on and 0 from 80 ms on: the items go from the top, 40 and 32 ms
// apart. From 0 to 6 the spring passes 1, 2, 3, 4 after 25.9, 42.0, 59.3 and 80.9 ms, and
// is last 1 from its end after 114.4 ms: in steps of 8 ms the items come 32, 48, 64, 88
// and, the two at the top together, 120 ms after the count began.
// An item that is shown goes to its width by the fast spatial spring (toggleScene has its
// numbers), never below none, and to the opacity 1 by the fast effects spring, a damping
// ratio of 1 and a stiffness of 3800 in both schemes: 1 - (1 + w t) e^(-w t) with
// w = 61.64 a second, which is 0.435 after 24 ms and 0.586 after 32 ms.
//
// The opacity is not followed as a quantity: the measuring knows the box of a color. Two
// moments of it are in the tracks of the scenes of three items. Over its tint an item is
// found from the first step of its opacity on; over white from one half on, the fourth
// step. The part `column` of those scenes is the second: it begins 32 ms after the item
// at the bottom, and its height steps when the items above pass one half.
@Composable
private fun BoxScope.MarkedMenu(
    expanded: Boolean,
    colors: List<Color>,
    left: Int,
    tinted: Boolean,
    alignment: Alignment.Horizontal = Alignment.End,
    rtl: Boolean = false,
    buttonHeight: Int = BUTTON,
    contentColor: Color? = null,
    contentAt: Int = colors.lastIndex,
) {
    Box(Modifier.align(Alignment.TopStart).offset(x = left.dp).width(ROOM.dp).fillMaxHeight()) {
        if (tinted) {
            colors.reversed().forEachIndexed { fromBottom, color ->
                val below =
                    BUTTON_PADDING_BOTTOM +
                        buttonHeight +
                        BUTTON_TO_ITEMS +
                        fromBottom * (ITEM_HEIGHT + ITEM_SPACING)
                Box(
                    Modifier.align(Alignment.BottomStart)
                        .offset(y = -(below - ITEM_SPACING / 2).dp)
                        .width(ROOM.dp)
                        .height((ITEM_HEIGHT + ITEM_SPACING).dp)
                        .background(tint(color))
                )
            }
        }
        CompositionLocalProvider(
            LocalLayoutDirection provides if (rtl) LayoutDirection.Rtl else LayoutDirection.Ltr
        ) {
            Box(
                Modifier.fillMaxSize(),
                contentAlignment =
                    if (alignment == Alignment.Start) Alignment.BottomStart
                    else Alignment.BottomEnd,
            ) {
                FloatingActionButtonMenu(
                    expanded = expanded,
                    button = { Box(Modifier.size(BUTTON.dp, buttonHeight.dp).background(beside)) },
                    horizontalAlignment = alignment,
                ) {
                    colors.forEachIndexed { index, color ->
                        FloatingActionButtonMenuItem(
                            onClick = {},
                            text = {},
                            icon = {
                                Box(
                                    Modifier.size(24.dp)
                                        .then(
                                            if (contentColor != null && index == contentAt)
                                                Modifier.background(contentColor)
                                            else Modifier
                                        )
                                )
                            },
                            containerColor = color,
                        )
                    }
                }
            }
        }
    }
}

// A menu of three items is 16 + 56 + 8 + 3 * 56 + 2 * 4 = 256 high; the scene is 272, so
// its items stand at 16 to 72, 76 to 132 and 136 to 192 and its button at 200 to 256.
private const val THREE_HEIGHT = 272

private val three = listOf(top, middle, bottom)

// Two menus of three items side by side. In the first, in the left half, each item has
// its own color over a strip of its tint: its box from the first step of its way on. In
// the second all items have one color over white: the part `column`. The items stand at
// 32 to 104 and at 152 to 224. With `iconOnColumn` the second menu is black and the block
// in the place of the icon of its item at the top is the part `icon` (itemIcon).
private fun menuOfThreeScene(name: String, expand: Boolean, iconOnColumn: Boolean = false) =
    Scene(
        id = "fab_menu/$name",
        widthDp = 240,
        heightDp = THREE_HEIGHT,
        durationMs = 600,
        parts = if (iconOnColumn) three + columnOfIcon + itemIcon else three + column,
    ) { state ->
        val expanded = expand == state.triggered
        val columnColor = if (iconOnColumn) columnOfIcon.color else column.color
        WithoutRipple {
            MarkedMenu(expanded, three.map { it.color }, left = 0, tinted = true)
            MarkedMenu(
                expanded,
                three.map { columnColor },
                left = ROOM,
                tinted = false,
                contentColor = if (iconOnColumn) itemIcon.color else null,
                contentAt = 0,
            )
        }
    }

// One menu of three items in the middle of the scene, each item in its own color over a
// strip of its tint, and the block in the place of the icon of the item at the bottom in
// the color of the part `content`. The items are at the left side of the menu and grow to the
// right: from 76 to 148. The block stands 24 from the left end of its item, at 100 to
// 124, and is seen once the item is wider than 24 and more than half opaque.
private fun menuAtTheLeftScene(name: String, alignment: Alignment.Horizontal, rtl: Boolean) =
    Scene(
        id = "fab_menu/$name",
        widthDp = 240,
        heightDp = THREE_HEIGHT,
        durationMs = 600,
        parts = three + contentBlock,
    ) { state ->
        WithoutRipple {
            MarkedMenu(
                state.triggered,
                three.map { it.color },
                left = 60,
                tinted = true,
                alignment = alignment,
                rtl = rtl,
                contentColor = contentBlock.color,
            )
        }
    }

// Six items in one color over its tint, the part `column`: the box around the items that
// are placed, which grows upward by an item, or by two, at each step of the count, and
// shrinks from the top as the count goes back: from 6 to 0 the count is 5 with the first
// step, at 8 ms, 4, 3, 2 and 1 from 32, 48, 64 and 88 ms on, and 0 from 120 ms on. An item
// that goes is found until its opacity is gone or it has no width left. The scene has the
// height of the screen, which six items, five spaces, the 8 above the button and the 16
// below it leave 20 of: the block in the place of the button is that high. A menu that is
// higher than its room is scrolled by the original (FloatingActionButtonMenu.kt:227-239,
// 294), which the port does not do.
private fun menuOfSixScene(name: String, expand: Boolean) =
    Scene(
        id = "fab_menu/$name",
        widthDp = 240,
        heightDp = 400,
        durationMs = 600,
        parts = listOf(column),
    ) { state ->
        WithoutRipple {
            Box(Modifier.fillMaxSize().background(tint(column.color)))
            MarkedMenu(
                expand == state.triggered,
                List(6) { column.color },
                left = 60,
                tinted = false,
                buttonHeight = 20,
            )
        }
    }

// A pressed surface without its ripple: nothing is pressed in these scenes, and nothing
// of the platform's clock is to come into them (ButtonGroupScenes.kt, WithoutRipple).
@Composable
private fun WithoutRipple(content: @Composable () -> Unit) {
    CompositionLocalProvider(LocalRippleConfiguration provides null, content = content)
}

val fabMenuScenes =
    toggleSizes.map { toggleScene(it, check = true) } +
        toggleSizes.map { toggleScene(it, check = false) } +
        listOf(
            menuOfThreeScene("menu_expand_3", expand = true),
            menuOfThreeScene("menu_collapse_3", expand = false, iconOnColumn = true),
            menuOfSixScene("menu_expand_6", expand = true),
            menuOfSixScene("menu_collapse_6", expand = false),
            // The items at the start side of the menu.
            menuAtTheLeftScene("menu_expand_start_aligned", Alignment.Start, rtl = false),
            // The items at the end side, which is the left one in a layout from right to
            // left.
            menuAtTheLeftScene("menu_expand_rtl", Alignment.End, rtl = true),
        )
