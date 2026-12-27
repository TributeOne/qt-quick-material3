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

import QtQuick
import Material3Compare

Scene {
    id: scene

    property bool expand: true
    readonly property bool expanded: scene.expand === scene.triggered

    markers: ({
            top: "#FF00FF",
            middle: "#00FFFF",
            bottom: "#FFFF00",
            column: "#0000FF"
        })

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
        colors: [scene.markers.column, scene.markers.column, scene.markers.column]
        expanded: scene.expanded
        height: parent.height
        x: 120
    }
}
