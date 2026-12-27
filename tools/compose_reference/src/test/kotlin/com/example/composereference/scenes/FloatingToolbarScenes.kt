// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class, ExperimentalMaterial3Api::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.offset
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.material3.BottomAppBarDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.FlexibleBottomAppBar
import androidx.compose.material3.FloatingToolbarDefaults
import androidx.compose.material3.FloatingToolbarHorizontalFabPosition
import androidx.compose.material3.FloatingToolbarVerticalFabPosition
import androidx.compose.material3.HorizontalFloatingToolbar
import androidx.compose.material3.LocalRippleConfiguration
import androidx.compose.material3.VerticalFloatingToolbar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalLayoutDirection
import androidx.compose.ui.unit.LayoutDirection
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.Scene

// ---------------------------------------------------------------------------------------
// The floating toolbars (FloatingToolbar.kt).
// ---------------------------------------------------------------------------------------

// The colors. A part that lies on another one differs from it in one channel only: the
// mix of two colors at the edge between them, or where a part is cut, can come close to a
// third color only if the two differ in two channels the opposite way (magenta and cyan
// mix to a color near blue). So the block of an item on its container is magenta or cyan
// on blue, yellow or black on red; a container or a button on the white of the scene mixes
// with white, which is close to no marker.
//
// The horizontal toolbar: its container, and the blocks of the items of its leading and of
// its trailing content, or the block of an item of its content and its button.
private val horizontal = Part("horizontal", Color(0xFF0000FF))
private val horizontalLeading = Part("horizontal_leading", Color(0xFFFF00FF))
private val horizontalTrailing = Part("horizontal_trailing", Color(0xFF00FFFF))
private val horizontalItem = Part("horizontal_item", Color(0xFFFF00FF))
private val horizontalButton = Part("horizontal_button", Color(0xFF00FFFF))

// The vertical toolbar likewise.
private val vertical = Part("vertical", Color(0xFFFF0000))
private val verticalLeading = Part("vertical_leading", Color(0xFFFFFF00))
private val verticalTrailing = Part("vertical_trailing", Color(0xFF000000))
private val verticalItem = Part("vertical_item", Color(0xFFFFFF00))
private val verticalButton = Part("vertical_button", Color(0xFF000000))

// An item of a toolbar: a box of 48, the size of an icon button with its room for the
// finger, and in its middle a block of 24, the size of an icon, in `color`; without a
// color the box alone. A toolbar cuts its contents, and a block that lies 12 inside its
// item says by where it is seen at which side of its room the item stands: a block as
// large as the item would be the room itself.
@Composable
private fun Item(color: Color? = null) {
    Box(Modifier.size(48.dp), contentAlignment = Alignment.Center) {
        if (color != null) {
            Box(Modifier.size(24.dp).background(color))
        }
    }
}

// A room of the scene's width, `height` high, that begins `top` below the scene's upper
// edge, with what it is given in its middle; `rtl`: laid out from right to left.
@Composable
private fun BoxScope.Room(
    top: Int,
    height: Int,
    rtl: Boolean = false,
    content: @Composable () -> Unit,
) {
    Box(
        Modifier.align(Alignment.TopStart).offset(y = top.dp).size(240.dp, height.dp),
        contentAlignment = Alignment.Center,
    ) {
        CompositionLocalProvider(
            LocalLayoutDirection provides if (rtl) LayoutDirection.Rtl else LayoutDirection.Ltr,
            content = content,
        )
    }
}

// The scenes floating_toolbar/toolbar_expand, toolbar_collapse and toolbar_expand_rtl: a
// horizontal toolbar in the middle of the upper 80 of the scene and, unless `rtl`, a
// vertical one in the middle of the 200 below. Each has a content of
// one item without a block, which is always shown, and a leading and a trailing content
// of one item with a block (FloatingToolbar.kt:1498-1561, 1722-1785).
//
// A toolbar is 64 across and 8 + 48 + 8 = 64 long while it is collapsed, 160 while it is
// expanded (:634, 677-683). A toolbar stands in the middle of its room, so it grows to
// both sides. The leading and the trailing content each stand in a box whose length moves
// by the fast spatial spring of the motion scheme (:695-699, 739-755; FabMenuScenes.kt has
// its numbers): from none to 48 and, with the expressive scheme, on to 52.5, and back to
// none and never below. What is seen of each:
// - the container: its length is 64 and the two boxes, so 64 to 160 and on to 169.1;
// - a block: it lies 12 to 36 from the side of its box at which its content stands, and is
//   seen as far as the box reaches. On a way in the horizontal leading content stands at
//   the left of its box and the trailing one at the right (:1517, 1552), the outer ends:
//   each block moves outward with the outer end of its box, and is seen from a box of 12
//   on and whole from 36 on. On a way out the leading content stands at the right and the
//   trailing one at the left (:1518, 1553), the inner ends: each block stands still, 12
//   from the content, and is covered from its outer side once its box is shorter than 36.
//   The vertical leading content stands at the bottom of its box and the trailing one at
//   the top on both ways (:1741-1742, 1776-1777), the inner ends: the blocks stand still
//   beside the content on both ways.
// - `rtl`: the leading content is at the right of the toolbar; the sides in a box are
//   those of the scene all the same (compose animation: EnterExitTransition.kt:1403).
//
// Not compared by these scenes: the colors, an item's place across the toolbar where it
// is lower than its row, the vibrant colors, a toolbar with more than one item in a
// content, where the item of the content in the middle stands, which has no block, and
// what the round shape of a toolbar cuts in the original and not in the port
// (FloatingToolbar.kt:1502-1506), which nothing reaches here.
private fun toolbarScene(name: String, expand: Boolean, rtl: Boolean = false) =
    Scene(
        id = "floating_toolbar/$name",
        widthDp = 240,
        heightDp = if (rtl) 80 else 280,
        durationMs = 600,
        parts =
            listOf(horizontal, horizontalLeading, horizontalTrailing) +
                if (rtl) emptyList() else listOf(vertical, verticalLeading, verticalTrailing),
    ) { state ->
        val expanded = expand == state.triggered
        ToolbarWithoutRipple {
            Room(top = 0, height = 80, rtl = rtl) {
                HorizontalFloatingToolbar(
                    expanded = expanded,
                    colors =
                        FloatingToolbarDefaults.standardFloatingToolbarColors(
                            toolbarContainerColor = horizontal.color
                        ),
                    leadingContent = { Item(horizontalLeading.color) },
                    trailingContent = { Item(horizontalTrailing.color) },
                ) {
                    Item()
                }
            }
            if (!rtl) {
                Room(top = 80, height = 200) {
                    VerticalFloatingToolbar(
                        expanded = expanded,
                        colors =
                            FloatingToolbarDefaults.standardFloatingToolbarColors(
                                toolbarContainerColor = vertical.color
                            ),
                        leadingContent = { Item(verticalLeading.color) },
                        trailingContent = { Item(verticalTrailing.color) },
                    ) {
                        Item()
                    }
                }
            }
        }
    }

// The scenes floating_toolbar/toolbar_fab_*: a horizontal toolbar beside a floating action
// button in the middle of the upper 96 of the scene and, unless `rtl`, a
// vertical one in the middle of the 184 below (FloatingToolbar.kt:1564-1695, 1788-1919).
// The content of each is two items, the first with a block; the button is the original's
// StandardFloatingActionButton without a content (:887-911).
//
// The toolbar at its own length is 8 + 96 + 8 = 112, and the whole is always that, the gap
// of 8 and the smallest button, 56: 176 long and 80 across (:1153, 1160, 1658-1662). The
// progress goes between 0, collapsed, and 1, expanded, by the fast spatial spring
// (:1580-1581). The toolbar is 112 times the progress long, never less than nothing nor
// more than 112 (:1643-1656), and 64 across; the button is a square of 80 less 24 times
// the progress (:1629-1639): 56 beside the expanded toolbar, 80 beside the collapsed one,
// and with the expressive scheme down to 53.7 and up to 82.3 on its way. The button keeps
// its outer edge; the toolbar keeps the edge at the button's side (:1664-1675). The
// content stands at the toolbar's start, inside the padding of 8 at both ends, so its
// first block lies 20 to 44 from that start and is seen as far as the toolbar less 8
// reaches: beside a button at the end the block moves with the toolbar's far edge and is
// covered at the button's side once the toolbar is shorter than 52; beside a button at
// the start, or at the top, the far edge of the toolbar is its end, and the block stands
// still beside the button and is covered from the far side, from the same length on.
//
// The button is placed after the toolbar and lies over it (:1658-1675). It is wider than
// 64, the 56 of the smallest button and the gap, while the progress is below 2/3, and
// then covers the toolbar's end at its side. So the parts `horizontal` and `vertical`
// are the toolbar from its far edge to the button's inner edge: 112 times the progress
// above 2/3, and 136 times the progress less 16 below it, which is nothing below a
// progress of 0.118, where the part is gone. Which edge of the toolbar stands still is
// seen only above 2/3; below it the edge that is seen at the button's side is the
// button's.
//
// - `startTop`: the buttons are at the start and at the top; at the end and at the bottom
//   otherwise, which is the original's default (:286-287, 455-456).
// - `rtl`: the horizontal toolbar alone, laid out from right to left, its button at the
//   end, which is the left side there.
//
// The shadows are the original's: that of the button, and that of the toolbar, which goes
// with the progress (:1681-1686). Over white a shadow is far from every marker.
//
// Not compared by these scenes: the colors, the shadows, the button's corners and its
// content, and a content that is longer than its room, which the original scrolls
// (:1591).
private fun fabToolbarScene(
    name: String,
    expand: Boolean,
    startTop: Boolean = false,
    rtl: Boolean = false,
) =
    Scene(
        id = "floating_toolbar/$name",
        widthDp = 240,
        heightDp = if (rtl) 96 else 280,
        durationMs = 600,
        parts =
            listOf(horizontal, horizontalItem, horizontalButton) +
                if (rtl) emptyList() else listOf(vertical, verticalItem, verticalButton),
    ) { state ->
        val expanded = expand == state.triggered
        ToolbarWithoutRipple {
            Room(top = 0, height = 96, rtl = rtl) {
                HorizontalFloatingToolbar(
                    expanded = expanded,
                    floatingActionButton = {
                        FloatingToolbarDefaults.StandardFloatingActionButton(
                            onClick = {},
                            containerColor = horizontalButton.color,
                        ) {}
                    },
                    colors =
                        FloatingToolbarDefaults.standardFloatingToolbarColors(
                            toolbarContainerColor = horizontal.color
                        ),
                    floatingActionButtonPosition =
                        if (startTop) FloatingToolbarHorizontalFabPosition.Start
                        else FloatingToolbarHorizontalFabPosition.End,
                ) {
                    Item(horizontalItem.color)
                    Item()
                }
            }
            if (!rtl) {
                Room(top = 96, height = 184) {
                    VerticalFloatingToolbar(
                        expanded = expanded,
                        floatingActionButton = {
                            FloatingToolbarDefaults.StandardFloatingActionButton(
                                onClick = {},
                                containerColor = verticalButton.color,
                            ) {}
                        },
                        colors =
                            FloatingToolbarDefaults.standardFloatingToolbarColors(
                                toolbarContainerColor = vertical.color
                            ),
                        floatingActionButtonPosition =
                            if (startTop) FloatingToolbarVerticalFabPosition.Top
                            else FloatingToolbarVerticalFabPosition.Bottom,
                    ) {
                        Item(verticalItem.color)
                        Item()
                    }
                }
            }
        }
    }

// Nothing is pressed in these scenes, and nothing of the platform's clock is to come into
// them (ButtonGroupScenes.kt, WithoutRipple).
@Composable
private fun ToolbarWithoutRipple(content: @Composable () -> Unit) {
    CompositionLocalProvider(LocalRippleConfiguration provides null, content = content)
}

// The names are those of the port's list (its docs/components.md, "Floating toolbars").
// That list has one name for the horizontal and the vertical toolbar and for the two
// places of the button; a scene holds a horizontal and a vertical toolbar, and the two
// scenes with the buttons at the start and at the top have the list's name and
// `_start_top`.
val floatingToolbarScenes =
    listOf(
        toolbarScene("toolbar_expand", expand = true),
        toolbarScene("toolbar_collapse", expand = false),
        toolbarScene("toolbar_expand_rtl", expand = true, rtl = true),
        fabToolbarScene("toolbar_fab_collapse", expand = false),
        fabToolbarScene("toolbar_fab_expand", expand = true),
        fabToolbarScene("toolbar_fab_collapse_start_top", expand = false, startTop = true),
        fabToolbarScene("toolbar_fab_expand_start_top", expand = true, startTop = true),
        fabToolbarScene("toolbar_fab_collapse_rtl", expand = false, rtl = true),
    )

// ---------------------------------------------------------------------------------------
// The flexible bottom app bar (AppBar.kt:1286-1388).
// ---------------------------------------------------------------------------------------

// The items of a bar, from the start.
private val first = Part("first", Color(0xFFFF00FF))
private val second = Part("second", Color(0xFF00FFFF))
private val third = Part("third", Color(0xFFFFFF00))
private val fourth = Part("fourth", Color(0xFFFF0000))
private val fifth = Part("fifth", Color(0xFF0000FF))

// A bar 239 wide, at the left of a scene of 240, and 64 high (AppBar.kt:2352), white, with
// items that are blocks of `itemWidth` by 48 in the middle of its height (:1385). Nothing
// moves: the scene is still, and what is compared is where the items are. The bar has 16
// before and after its items (:2342-2346), which leaves them 207. The bar's width is odd
// so that the shares of it fall between device pixels; the scene's is not, since the
// capture program of the Qt side cannot make a picture of an odd number of device pixels
// (717: it made one of 718).
//
// - docked_space_between: three items of 48 in the original's default arrangement,
//   Arrangement.SpaceBetween (:2355). The room between two of them is (207 - 144) / 2 =
//   31.5: the items begin at 16, 95.5 and 175, which are 48, 286.5 and 525 device pixels.
// - docked_fixed: five items of 12, 32 apart and together in the middle (:2360-2361):
//   they are 5 * 12 + 4 * 32 = 188 long and begin (207 - 188) / 2 = 9.5 after the padding,
//   at 25.5, 69.5, 113.5, 157.5 and 201.5, each a half device pixel off a whole one. Five
//   items of 48 would not fit into the screen's width; what the two sides do with items
//   that do not fit is not compared.
//
// Not compared by these scenes: the colors, a bar's height of an app's own, the insets of
// a window, which the bar is given none of here, and a mirrored layout.
private fun dockedScene(
    name: String,
    parts: List<Part>,
    itemWidth: Int,
    arrangement: Arrangement.Horizontal,
) =
    Scene(
        id = "flexible_bottom_app_bar/$name",
        widthDp = 240,
        heightDp = 64,
        durationMs = 96,
        parts = parts,
        still = true,
    ) { _ ->
        FlexibleBottomAppBar(
            modifier = Modifier.align(Alignment.TopStart).width(239.dp),
            containerColor = Color.White,
            horizontalArrangement = arrangement,
            windowInsets = WindowInsets(0, 0, 0, 0),
        ) {
            parts.forEach { part -> Box(Modifier.size(itemWidth.dp, 48.dp).background(part.color)) }
        }
    }

val flexibleBottomAppBarScenes =
    listOf(
        dockedScene(
            "docked_space_between",
            listOf(first, second, third),
            itemWidth = 48,
            arrangement = BottomAppBarDefaults.FlexibleHorizontalArrangement,
        ),
        dockedScene(
            "docked_fixed",
            listOf(first, second, third, fourth, fifth),
            itemWidth = 12,
            arrangement = BottomAppBarDefaults.FlexibleFixedHorizontalArrangement,
        ),
    )
