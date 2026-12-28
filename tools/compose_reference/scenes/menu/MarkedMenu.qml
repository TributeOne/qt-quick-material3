// SPDX-License-Identifier: BSD-3-Clause

// The series menu/open, menu/close and menu/open_from_end: the style's Menu with one group of
// three entries without texts, 120 wide and 148 high. It is opened or closed with the trigger.
// The surface of the group has the marker color, as the original's side gives one to its
// group: it is set on the item groupItemAt(0), since a menu has no color properties of its own.
//
// anchor is the box of the item the menu belongs to, in the scene, and menuX and menuY are
// where the menu is in it, as in the original's scene (MenuScenes.kt): there the popup finds
// its place by its anchor, here the scene says it. What stays where it is while the menu is
// scaled follows from the two.
//
// The page below the menu has the color of the original's side too. The menu fades while it is
// scaled, and over this color, just farther than a half from the marker, the surface is found
// from an opacity of 1/128 on (m3series/measure.py, steps 1 and 3; navigation_bar/
// MarkedBar.qml), where over white it would be found from half its opacity on. The group's
// shadow is not shown, as the original's side has none: a shadow darkens the page around the
// surface, and what is darker than the page is closer to the marker.
//
// Not compared by these scenes: the opacity of the menu. Not covered either: the texts and the
// ink of the entries, the corners, the shadow, a menu that scrolls or is moved away from an
// edge, and a menu that is closed while it opens.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property rect anchor: Qt.rect(16, 48, 0, 0)
    // The group's surface, null until the menu is first opened
    readonly property MenuGroupSurface group: (menu.groupCount > 0 ? menu.groupItemAt(0) : null) as MenuGroupSurface
    property alias menuX: menu.x
    property alias menuY: menu.y
    // Whether the menu is open at the start
    property bool shown: false

    markers: ({
            surface: "#FF00FF"
        })

    Rectangle {
        anchors.fill: parent
        color: "#FF80FF"
    }

    Item {
        height: scene.anchor.height
        width: scene.anchor.width
        x: scene.anchor.x
        y: scene.anchor.y

        Menu {
            id: menu

            visible: scene.shown !== scene.triggered
            x: 0
            y: 0

            MenuGroup {
                MenuItem {}

                MenuItem {}

                MenuItem {}
            }
        }
    }

    Binding {
        property: "visible"
        target: scene.group?.shadowItem ?? null
        value: false
        when: scene.group !== null
    }

    Binding {
        property: "color"
        target: scene.group
        value: scene.markers.surface
        when: scene.group !== null
    }
}
