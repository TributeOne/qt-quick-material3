// SPDX-License-Identifier: BSD-3-Clause

// The series fab_menu/menu_expand_start_aligned and fab_menu/menu_expand_rtl: one menu of
// three items in the middle of a white box of 240 by 272, as on the original's side
// (FabMenuScenes.kt). Each item has its own marker color over a strip of its tint, and the
// icon of the item at the bottom is backed by a block in the marker color of `content`. The
// items are at the left side of the menu and grow to the right.
//
// alignment, rtl: those of the menu (MarkedMenu.qml).

import QtQuick
import Material3Compare

Scene {
    id: scene

    property alias alignment: menu.alignment
    property alias rtl: menu.rtl

    markers: ({
            top: "#FF00FF",
            middle: "#00FFFF",
            bottom: "#FFFF00",
            content: "#0000FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    MarkedMenu {
        id: menu

        colors: [scene.markers.top, scene.markers.middle, scene.markers.bottom]
        contentColor: scene.markers.content
        expanded: scene.triggered
        height: parent.height
        tinted: true
        x: 60
    }
}
