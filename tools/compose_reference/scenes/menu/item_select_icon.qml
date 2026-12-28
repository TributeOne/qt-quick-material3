// SPDX-License-Identifier: BSD-3-Clause

// The icon that only a selected entry has, and the text beside it, in an open menu with two
// entries that are selected with the trigger, as on the original's side (MenuScenes.kt,
// itemSelectIcon). The container of the first entry has a tint of the icon's marker, over
// which the icon is found from a low opacity on; that of the second one is white, where it is
// found from half its opacity on.
//
// The icon is a block of its size: a child of iconItem, which fills it, goes where it goes, and
// is cut and fades with it. The glyph itself is transparent. The text is a block of 40 by 20 in
// the place of the entry's label, which is empty: a child of labelItem. The blocks are
// antialiased, since the style rounds no place to whole device pixels.
//
// Not covered: an entry that has an icon of its own, which changes at once, and the way back.

pragma ComponentBehavior: Bound
import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property MenuGroupSurface group: (menu.groupCount > 0 ? menu.groupItemAt(0) : null) as MenuGroupSurface

    markers: ({
            icon: "#FF00FF",
            text: "#FFFF00",
            icon_over_white: "#00FFFF"
        })

    // An entry with the color of its container and that of its icon
    component Entry: MenuItem {
        id: entry

        required property color blockColor
        required property color containerColor

        checkable: true
        checked: scene.triggered

        Rectangle {
            antialiasing: true
            color: entry.blockColor
            height: 20
            parent: entry.iconItem
            width: 20
        }

        Binding {
            property: "color"
            target: entry.iconItem
            value: "#00000000"
            when: entry.iconItem !== null
        }

        Binding {
            property: "color"
            target: entry.containerItem
            value: entry.containerColor
            when: entry.containerItem !== null
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#ffffff"
    }

    Item {
        x: 16
        y: 48

        Menu {
            id: menu

            visible: true
            x: 0
            y: 0

            MenuGroup {
                Entry {
                    id: first

                    blockColor: scene.markers.icon
                    containerColor: "#FF80FF"
                }

                Entry {
                    blockColor: scene.markers.icon_over_white
                    containerColor: "#ffffff"
                }
            }
        }
    }

    Rectangle {
        antialiasing: true
        color: scene.markers.text
        height: 20
        parent: first.labelItem
        width: 40
        y: parent ? (parent.height - 20) / 2 : 0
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
        value: "#ffffff"
        when: scene.group !== null
    }
}
