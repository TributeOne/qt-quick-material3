// SPDX-License-Identifier: BSD-3-Clause

// A badge on the icon in an IconButton, at rest and hovered: it lies over the ink.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            box_0: surface(badge),
            container_0: surface(badge.background),
            label_0: text(badge.labelItem),
            icon_0: icon(button.iconItem),
            tap_target: surface(button)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    IconButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        icon.name: "mail"

        Badge {
            id: badge

            anchors.fill: parent
            label: "3"
            parent: button.iconItem
            z: 1

            Item {}
        }
    }
}
