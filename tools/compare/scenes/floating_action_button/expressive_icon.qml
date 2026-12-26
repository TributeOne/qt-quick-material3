// SPDX-License-Identifier: BSD-3-Clause

// A floating action button of Material 3 Expressive with an icon before its label, centered:
// enabled, hovered, focused, pressed and disabled. The part container is the
// button's background, label is the line of the label, icon is the square of the icon, and
// tap_target is the button itself.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    Theme.styleVariant: Theme.Material3Expressive
    parts: ({
            container: surface(button.background),
            label: text(button.labelItem),
            icon: icon(button.iconItem),
            tap_target: surface(button)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    FloatingActionButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        icon.name: "add"
        text: "Label"
    }
}
