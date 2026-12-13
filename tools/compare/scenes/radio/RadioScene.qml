// SPDX-License-Identifier: BSD-3-Clause

// The scenes radio/*: one radio button, centered: enabled, hovered, focused, pressed, released
// and disabled. The part tap_target is the radio button itself, 48 x 48 on ios and 32 x 32 on
// macos; ring is the painted circle of 18 in its middle.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias checked: radio.checked

    parts: ({
            ring: surface((radio.indicator as RadioIndicator).ringItem),
            tap_target: surface(radio)
        })
    target: radio

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    RadioButton {
        id: radio

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
    }
}
