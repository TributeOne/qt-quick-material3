// SPDX-License-Identifier: BSD-3-Clause

// The scenes icon_button/*: one icon button of one variant, centered:
// enabled, hovered, focused, pressed and disabled. A scene that has a
// selected state sets checkable, checked and selectedIcon; without them the
// button is a plain one, not a toggle button that is off. The part container
// is the button's background, icon is the square of the icon and tap_target
// is the button itself, which is larger than its container where the theme
// pads buttons to the minimum interactive size. The scenes of the Material 3
// Expressive form (expressive_*) set Theme.styleVariant on the scene and, where
// they have one, the shape variant.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias checkable: button.checkable
    property alias checked: button.checked
    property alias selectedIcon: button.selectedIcon
    property alias shapeVariant: button.shapeVariant
    property alias variant: button.variant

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

    IconButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        icon.name: "bookmark_border"
    }
}
