// SPDX-License-Identifier: BSD-3-Clause

// A filled tonal button of Material 3 Expressive with the label alone,
// centered: enabled, hovered, focused, pressed and disabled. The part
// container is the button's background, label is the line of the label and
// tap_target is the button itself, which is larger than its container: the
// tap target of the Expressive form is padded on every platform.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    Theme.styleVariant: Theme.Material3Expressive
    parts: ({
            container: surface(button.background),
            label: text(button.labelItem),
            tap_target: surface(button)
        })
    target: button

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    FilledButton {
        id: button

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        tonal: true
        text: "Label"
    }
}
