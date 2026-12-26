// SPDX-License-Identifier: BSD-3-Clause

// The small floating action button of Material 3 Expressive, 40 wide and high, in a tap target of 48 where the theme pads it, with its icon,
// centered: enabled, hovered, focused, pressed and disabled. The part container is the
// button's background, icon is the square of the icon and tap_target is the button itself.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    Theme.styleVariant: Theme.Material3Expressive
    parts: ({
            container: surface(button.background),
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
        type: FloatingActionButton.Small
        icon.name: "add"
    }
}
