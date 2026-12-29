// SPDX-License-Identifier: BSD-3-Clause

// A submenu that is opened beside its entry, which is 80 by 48 at (16, 100). The port puts its
// first entry level with the entry it belongs to, as the menu anchor of Flutter does, and the
// original the upper edge of the popup (src/material3/menu/Menu.qml): the scene moves the submenu
// down by those 2, with its alignmentOffset, so that both sides have it at (96, 100).
//
// The surface of the submenu's group has the marker color, and neither the entry nor the menu it
// belongs to is shown: this scene is about the submenu's motion (MarkedMenu.qml).

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    readonly property MenuGroupSurface group: (submenu.groupCount > 0 ? submenu.groupItemAt(0) : null) as MenuGroupSurface

    markers: ({
            surface: "#FF00FF"
        })

    onTriggeredChanged: {
        if (scene.triggered)
            submenu.open();
    }

    Rectangle {
        anchors.fill: parent
        color: "#FF80FF"
    }

    // the menu of the entry, open and not seen: its entry begins 2 below its upper edge
    Menu {
        x: 16
        y: 98
        width: 80
        visible: true
        opacity: 0

        Menu {
            id: submenu

            alignmentOffset: Qt.point(0, 2)

            MenuItem {}

            MenuItem {}

            MenuItem {}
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
