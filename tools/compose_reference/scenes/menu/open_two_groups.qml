// SPDX-License-Identifier: BSD-3-Clause

// A menu with two groups of two entries that is opened: the two surfaces, each 100 high, 2
// apart. As MarkedMenu.qml, with a second marker and a page that is just farther than a half
// from both (MenuScenes.kt).

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property MenuGroupSurface first: (menu.groupCount > 0 ? menu.groupItemAt(0) : null) as MenuGroupSurface
    readonly property MenuGroupSurface last: (menu.groupCount > 1 ? menu.groupItemAt(1) : null) as MenuGroupSurface

    markers: ({
            surface: "#FF00FF",
            second: "#FF0000"
        })

    Rectangle {
        anchors.fill: parent
        color: "#FF8080"
    }

    // The item the menu belongs to, without a size
    Item {
        x: 16
        y: 48

        Menu {
            id: menu

            visible: scene.triggered
            x: 0
            y: 0

            MenuGroup {
                MenuItem {}

                MenuItem {}
            }

            MenuGroup {
                MenuItem {}

                MenuItem {}
            }
        }
    }

    Binding {
        property: "visible"
        target: scene.first?.shadowItem ?? null
        value: false
        when: scene.first !== null
    }

    Binding {
        property: "visible"
        target: scene.last?.shadowItem ?? null
        value: false
        when: scene.last !== null
    }

    Binding {
        property: "color"
        target: scene.first
        value: scene.markers.surface
        when: scene.first !== null
    }

    Binding {
        property: "color"
        target: scene.last
        value: scene.markers.second
        when: scene.last !== null
    }
}
