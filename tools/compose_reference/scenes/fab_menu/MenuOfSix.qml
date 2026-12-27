// SPDX-License-Identifier: BSD-3-Clause

// The series fab_menu/menu_expand_6 and fab_menu/menu_collapse_6: one menu of six items on
// a box of 240 by 400 in the tint of the marker color of `column`, which all six items
// have, as on the original's side (FabMenuScenes.kt): the box around the items that are
// placed grows upward by an item, or by two, at each step of the count, and shrinks from
// the top as the count goes back. The block in the place of the button is 20 high, which is
// what six items leave of the screen's height.
//
// expand: whether the trigger expands the menu; it collapses it otherwise.

import QtQuick
import Material3Compare

Scene {
    id: scene

    property bool expand: true

    markers: ({
            column: "#0000FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#8080FF"
    }

    MarkedMenu {
        buttonHeight: 20
        colors: [scene.markers.column, scene.markers.column, scene.markers.column, scene.markers.column, scene.markers.column, scene.markers.column]
        expanded: scene.expand === scene.triggered
        height: parent.height
        x: 60
    }
}
