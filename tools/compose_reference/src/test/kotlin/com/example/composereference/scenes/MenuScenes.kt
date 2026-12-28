// SPDX-License-Identifier: BSD-3-Clause
@file:OptIn(ExperimentalMaterial3ExpressiveApi::class)

package com.example.composereference.scenes

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxScope
import androidx.compose.foundation.layout.ColumnScope
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.material3.CheckableDropdownMenuItem
import androidx.compose.material3.DropdownMenuGroup
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.DropdownMenuPopup
import androidx.compose.material3.ExperimentalMaterial3ExpressiveApi
import androidx.compose.material3.MenuDefaults
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.test.onNodeWithTag
import androidx.compose.ui.test.performMouseInput
import androidx.compose.ui.unit.dp
import com.example.composereference.Part
import com.example.composereference.SCREEN_HEIGHT_DP
import com.example.composereference.SCREEN_WIDTH_DP
import com.example.composereference.Scene

// The original of these scenes is Compose's grouped menu: DropdownMenuPopup (Menu.kt:208-234)
// with DropdownMenuGroup (Menu.kt:275-307) and the items made for it. Its DropdownMenu looks the
// same with every theme and is not what the port's menu follows with Material 3 Expressive
// (docs/decisions/0032). Both motion schemes play the grouped menu: a series is always one of
// the port with that level, and the scheme is only that of its springs.
//
// Every scene is as large as the screen: the menu is a window of its own, and the picture of
// all windows together is the box around them, which is the scene's box only when that is the
// whole screen. No menu has a shadow: it darkens the page around the surface, and what is
// darker than the page is closer to the marker.

// The menu's surface, that of its only group or of its first one.
private val surface = Part("surface", Color(0xFFFF00FF))

// The surface of the second group. It differs from the first one's marker in blue only, so no
// mix of either with the page is close to the other marker.
private val second = Part("second", Color(0xFFFF0000))

// What lies below a menu of one group that fades. A marker that fades over a color far from it
// is only found from half its opacity on. Over this color, which is just farther than a half
// from the marker (128 of 255 in green, the body of a part ends at 127), the surface is found
// from an opacity of 1/128 on, and the measuring takes the background's closeness out again
// (m3series/measure.py, steps 1 and 3; NavigationBarScenes.kt).
private val page = Color(0xFFFF80FF)

// The same below the two groups: 128 from the first marker in green, and from the second one in
// green and in blue.
private val pageOfTwo = Color(0xFFFF8080)

// The upper left corner of the menus is at (16, 48): 48 is the least distance the popup keeps
// from the upper edge of the window, 8 from its sides (MenuPosition.kt, verticalMargin and
// horizontalMargin). The anchor is the box the popup is composed in. This one has no size.
@Composable
private fun PointAnchor(content: @Composable BoxScope.() -> Unit) =
    Box(Modifier.padding(start = 16.dp, top = 48.dp), content = content)

// A group with its surface in one color, without a shadow, and with the shapes of its place.
@Composable
private fun Group(
    color: Color,
    index: Int = 0,
    count: Int = 1,
    content: @Composable ColumnScope.() -> Unit,
) =
    DropdownMenuGroup(
        shapes = MenuDefaults.groupShape(index, count),
        containerColor = color,
        shadowElevation = 0.dp,
        content = content,
    )

// Entries without texts: 120 wide, the least width of 112 and 4 at each side, and 48 high.
@Composable
private fun PlainEntries(count: Int, modifier: Modifier = Modifier) =
    repeat(count) {
        DropdownMenuItem(
            onClick = {},
            text = {},
            shape = MenuDefaults.itemShape(it, count).shape,
            modifier = modifier,
        )
    }

// A menu of one group of three entries, 120 wide and 148 high, that is opened or closed with
// the trigger.
//
// Not compared by these scenes: the opacity of the menu. What is followed is where the surface
// is and how large; the page is tinted only so that the fading surface can be measured from a
// low opacity on. Not covered either: the texts and the ink of the entries, the corners, the
// shadow, a menu that scrolls or is moved away from an edge, and a menu that is closed while it
// opens.
private fun menuScene(
    name: String,
    openAtFirst: Boolean,
    anchor: @Composable (@Composable BoxScope.() -> Unit) -> Unit = { PointAnchor(it) },
) =
    Scene(
        id = "menu/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(surface),
    ) { state ->
        Box(Modifier.matchParentSize().background(page))
        anchor {
            DropdownMenuPopup(expanded = openAtFirst != state.triggered, onDismissRequest = {}) {
                Group(surface.color) { PlainEntries(3) }
            }
        }
    }

// A menu whose item is at the end of the screen, from (184, 8) to (224, 48). The menu does not
// fit from the item's start on, so its end is at the item's: it is at (104, 48). What stays
// where it is while it is scaled is the middle of what it has in common with the item, 204,
// which is 0.8333 of its width, at its upper edge (Menu.kt:2216-2242).
private val openFromEnd =
    menuScene("open_from_end", openAtFirst = false) { content ->
        Box(Modifier.padding(start = 184.dp, top = 8.dp).size(40.dp), content = content)
    }

// Two groups of two entries, each 100 high, 2 apart.
private val openTwoGroups =
    Scene(
        id = "menu/open_two_groups",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(surface, second),
    ) { state ->
        Box(Modifier.matchParentSize().background(pageOfTwo))
        PointAnchor {
            DropdownMenuPopup(expanded = state.triggered, onDismissRequest = {}) {
                Group(surface.color, index = 0, count = 2) { PlainEntries(2) }
                Spacer(Modifier.height(MenuDefaults.GroupSpacing))
                Group(second.color, index = 1, count = 2) { PlainEntries(2) }
            }
        }
    }

// The containers of the first and of the middle entry of three, each through a slit at its
// right end (CornerSlit.kt), and that of the last one as a whole.
private val first = Part("first", Color(0xFFFF00FF))
private val middle = Part("middle", Color(0xFF00FFFF))
private val fill = Part("fill", Color(0xFFFFFF00))

// The colors of the last entry's container: not selected, just farther than a half from the
// marker of `fill`, and selected, just closer (144 and 112 in blue, the body of a part ends at
// 127). So the part is there while the color is nearer to that of a selected entry, which is
// one moment of the way: 0.516 of it where the channels are mixed as they are, as the port does
// (docs/known-differences.md: "The container of a selected entry goes to its color through sRGB,
// where Compose goes through the Oklab color space"), and 0.543 through Oklab. The fast effects
// spring is at 0.435 after 24 ms and at 0.587 after 32 ms, so both mean the same picture. From
// white to a marker the two spaces would be one or two pictures apart, by the colors of the
// scene and not by those of a menu, which lie as close together as these.
private val notSelected = Color(0xFFFFFF90)
private val selected = Color(0xFFFFFF70)

// A menu that is open, with three entries that are selected, or no longer, with the trigger.
// The container of the first two has one color in every state and is followed for its corners:
// 12 above and 4 below for the first entry, 4 for the middle one, and 12 for a selected one. It
// is 44 high in the entry's 48 and 112 wide, 4 from the sides, and the slit is its last column.
//
// Not covered: the corners of the last entry of a group and of an only one, the colors of the
// texts and the icons, and an entry selected by a press, which shows its ink and, in the port,
// closes the menu.
private fun itemScene(name: String, selectedAtFirst: Boolean) =
    Scene(
        id = "menu/$name",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(first, middle, fill),
    ) { state ->
        PointAnchor {
            DropdownMenuPopup(expanded = true, onDismissRequest = {}) {
                Group(Color.White) {
                    listOf(first, middle, fill).forEachIndexed { index, part ->
                        CheckableDropdownMenuItem(
                            checked = selectedAtFirst != state.triggered,
                            onCheckedChange = {},
                            text = {},
                            shapes = MenuDefaults.itemShape(index, 3),
                            modifier = if (part == fill) Modifier else Modifier.columnSlit(at = 115),
                            colors =
                                MenuDefaults.selectableItemColors(
                                    containerColor = if (part == fill) notSelected else part.color,
                                    selectedContainerColor =
                                        if (part == fill) selected else part.color,
                                ),
                        )
                    }
                }
            }
        }
    }

// The icon that only a selected entry has, a block of 20, and the text beside it, one of 40 by
// 20. The first entry has the page's tint, over which its icon is found from a low opacity on:
// where the icon and the text are. The second one is white, and its icon is found from half its
// opacity on: one moment of the fade.
private val icon = Part("icon", Color(0xFFFF00FF))
private val text = Part("text", Color(0xFFFFFF00))
private val iconOverWhite = Part("icon_over_white", Color(0xFF00FFFF))

// Not covered: an entry that has an icon of its own, which changes at once, and the way back.
private val itemSelectIcon =
    Scene(
        id = "menu/item_select_icon",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(icon, text, iconOverWhite),
    ) { state ->
        PointAnchor {
            DropdownMenuPopup(expanded = true, onDismissRequest = {}) {
                Group(Color.White) {
                    listOf(icon to page, iconOverWhite to Color.White).forEachIndexed {
                        index,
                        (block, container) ->
                        CheckableDropdownMenuItem(
                            checked = state.triggered,
                            onCheckedChange = {},
                            text = {
                                if (block == icon) {
                                    Box(Modifier.size(40.dp, 20.dp).background(text.color))
                                }
                            },
                            shapes = MenuDefaults.itemShape(index, 2),
                            checkedLeadingIcon = {
                                Box(Modifier.size(20.dp).background(block.color))
                            },
                            colors =
                                MenuDefaults.selectableItemColors(
                                    containerColor = container,
                                    selectedContainerColor = container,
                                ),
                        )
                    }
                }
            }
        }
    }

private const val ENTRY = "entry"

// A group that a mouse was on and has left: its corners go from 16 to 8. The trigger puts a
// mouse on an entry, leaves it there for four frames of the clock, in which the group takes
// note of it (Menu.kt:286-292), and takes it out of the window. No corner moves before that:
// the shape of a group under the mouse is that of one no mouse was on (Menu.kt:2289-2301). The
// entry under the mouse and not the group is what the mouse is put on, and it has a hover of
// its own; what it shows lies under the cover.
//
// The whole menu is covered but for a slit at its right end: a group takes no modifier for its
// surface, and the menu of one group has the group's box.
private val groupHoverLeave =
    Scene(
        id = "menu/group_hover_leave",
        widthDp = SCREEN_WIDTH_DP,
        heightDp = SCREEN_HEIGHT_DP,
        durationMs = 600,
        parts = listOf(surface),
        trigger = {
            onNodeWithTag(ENTRY).performMouseInput {
                moveTo(center)
                exit(delayMillis = 64)
            }
        },
    ) {
        PointAnchor {
            DropdownMenuPopup(
                expanded = true,
                onDismissRequest = {},
                modifier = Modifier.cornerSlit(atEnd = true),
            ) {
                Group(surface.color) {
                    PlainEntries(1)
                    PlainEntries(1, Modifier.testTag(ENTRY))
                    PlainEntries(1)
                }
            }
        }
    }

val menuScenes =
    listOf(
        menuScene("open", openAtFirst = false),
        menuScene("close", openAtFirst = true),
        openFromEnd,
        openTwoGroups,
        itemScene("item_select", selectedAtFirst = false),
        itemScene("item_deselect", selectedAtFirst = true),
        itemSelectIcon,
        groupHoverLeave,
    )
