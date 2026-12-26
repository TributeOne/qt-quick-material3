// SPDX-License-Identifier: BSD-3-Clause

// The series menu/*: the style's Menu of three entries without texts, 112 wide and 160
// high, with its upper left corner at (16, 48) of the scene, where the original's side has
// its menu. It is opened or closed with the trigger. The surface has its marker color, as
// the original's side gives one to its menu: it is set on the rectangle of the menu's
// background, the part the style calls the container, which is the second child of the
// item the background draws in; a menu has no color properties of its own.
//
// The page below the menu has the color of the original's side too. The menu fades while
// it changes its size, and over this color, just farther than a half from the marker, the
// surface is found from an opacity of 1/128 on (m3series/measure.py, steps 1 and 3;
// navigation_bar/MarkedBar.qml), where over white it would be found from half its opacity
// on. The shadow, the first child of that item, is not shown, as the original's side has
// none: a shadow darkens the page around the surface, and what is darker than the page is
// closer to the marker.
//
// Not compared by these scenes: the opacity of the menu. What is followed is where the
// surface is and how large; the page is painted #FF80FF only so that the fading surface can
// be measured from a low opacity on. Not covered either: the entries, their texts and
// their ink, the shadow, a menu that scrolls or is moved away from an edge, and a menu that
// is closed while it opens.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // What the background draws in: the shadow and the surface
    readonly property Item layers: menu.background.children[0]
    // Whether the menu is open at the start
    property bool shown: false

    markers: ({
            surface: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#FF80FF"
    }

    Menu {
        id: menu

        visible: scene.shown !== scene.triggered
        x: 16
        y: 48

        MenuItem {}

        MenuItem {}

        MenuItem {}
    }

    Binding {
        property: "visible"
        target: scene.layers.children[0]
        value: false
    }

    Binding {
        property: "color"
        target: scene.layers.children[1]
        value: scene.markers.surface
    }
}
