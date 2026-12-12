// SPDX-License-Identifier: BSD-3-Clause

// The scenes checkbox/*: one check box, centered: enabled, hovered, focused,
// pressed, disabled and with an error. The part box is the painted box of 18,
// tap_target the check box itself, 48 x 48 where the theme pads tap targets
// and 40 x 40 where it does not.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property alias checkState: checkBox.checkState
    property alias tristate: checkBox.tristate

    parts: ({
            box: surface((checkBox.indicator as CheckBoxIndicator).boxItem),
            tap_target: surface(checkBox)
        })
    target: checkBox

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    CheckBox {
        id: checkBox

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        enabled: scene.sceneState !== "disabled"
        isError: scene.sceneState === "error"
    }
}
