// SPDX-License-Identifier: BSD-3-Clause

// A filled tonal button with its icon after its label
// (IconAlignment.end), centered:
// enabled and disabled. The part container is the button's background, label
// is the line of the label, icon is the square of the icon and tap_target is
// the button itself, which is larger than its container where the theme pads
// buttons to the minimum interactive size.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    parts: ({
            container: surface(button.background),
            label: text(button.labelItem),
            icon: icon(button.iconItem),
            tap_target: surface(button)
        })

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    FilledButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        icon.name: "add"
        iconAlignment: FilledButton.End
        text: "Label"
        tonal: true
    }
}
