// SPDX-License-Identifier: BSD-3-Clause

// A group that a mouse was on and has left, in an open menu of three entries: its corners go
// from 16 to 8, seen through a slit at its right end, as on the original's side (MenuScenes.kt,
// groupHoverLeave).
//
// The scene has no mouse: a series is set off by a change of state. With the trigger it writes
// wasHovered of the group's surface, which is what the surface keeps of a mouse that was on
// it, as the scenes of a pressed button set its down. So this scene compares how the corners go
// and not that a mouse on an entry is one on its group, which only the original's side shows.

import QtQuick
import Material3
import Material3Compare
import "../shared"

Scene {
    id: scene

    readonly property MenuGroupSurface group: (menu.groupCount > 0 ? menu.groupItemAt(0) : null) as MenuGroupSurface

    markers: ({
            surface: "#FF00FF"
        })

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
                MenuItem {}

                MenuItem {}

                MenuItem {}
            }
        }
    }

    CornerSlit {
        parent: scene.group
    }

    Binding {
        property: "wasHovered"
        target: scene.group
        value: true
        when: scene.group !== null && scene.triggered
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
