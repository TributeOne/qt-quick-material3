// SPDX-License-Identifier: BSD-3-Clause

// The series drawer/*: the style's Drawer, 180 wide as the original's sheet in its scene,
// without rounded corners, over a white box, open or closed by the trigger. Its surface has
// its marker color, as the original's side gives one to its sheet; the scrim is the style's own.
//
// No scene with a drag: where a drawer goes that is let go, and how, is the rule of the library
// it is ported from (material_ui 1.14.0: drawer.dart:653-675) at both levels.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // Whether the drawer is open at the start
    property bool shown: false

    markers: ({
            drawer: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Drawer {
        width: 180
        radius: 0
        backgroundColor: scene.markers.drawer
        visible: scene.shown !== scene.triggered
    }
}
