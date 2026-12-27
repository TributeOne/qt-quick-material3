// SPDX-License-Identifier: BSD-3-Clause

// The series fab_menu/menu_expand_3 and fab_menu/menu_collapse_3: two menus of three items
// side by side on a white box of 240 by 272, as on the original's side (FabMenuScenes.kt).
// In the first, in the left half, each item has its own marker color over a strip of its
// tint: its box from the first step of its way on. In the second all items have the marker
// color of `column` over white: the box around those of them that are more than half
// opaque. The opacity is not followed as a quantity; these two moments of it are in the
// series.
//
// expand: whether the trigger expands the menus; it collapses them otherwise.
// iconOnColumn: the second menu is black, and the icon of its item at the top is backed by
// a block in the marker color of `icon`, red. On a black item over white a red block that
// fades with its item as one picture is found exactly as long as the item is, while it is
// at least half opaque; one that is faded by itself, over the item's black, is found for a
// picture or two longer (FabMenuScenes.kt, itemIcon, has the numbers).

import QtQuick
import Material3Compare

Scene {
    id: scene

    property bool expand: true
    readonly property color columnColor: scene.iconOnColumn ? "#000000" : "#0000FF"
    readonly property bool expanded: scene.expand === scene.triggered
    property bool iconOnColumn: false

    markers: scene.iconOnColumn ? {
        top: "#FF00FF",
        middle: "#00FFFF",
        bottom: "#FFFF00",
        column: "#000000",
        icon: "#FF0000"
    } : {
        top: "#FF00FF",
        middle: "#00FFFF",
        bottom: "#FFFF00",
        column: "#0000FF"
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    MarkedMenu {
        colors: [scene.markers.top, scene.markers.middle, scene.markers.bottom]
        expanded: scene.expanded
        height: parent.height
        tinted: true
    }

    MarkedMenu {
        colors: [scene.columnColor, scene.columnColor, scene.columnColor]
        contentAt: 0
        contentColor: scene.iconOnColumn ? "#FF0000" : "#00000000"
        expanded: scene.expanded
        height: parent.height
        x: 120
    }
}
