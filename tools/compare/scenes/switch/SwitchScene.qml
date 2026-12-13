// SPDX-License-Identifier: BSD-3-Clause

// The scenes switch/*: one switch, centered: at rest, hovered, focused, pressed, disabled, let
// go after a press, and on its way when the value is set (the states toggle-). The part
// tap_target is the switch itself, 60 x 48 where the theme pads tap targets and 60 x 40 where
// it does not, track the painted track of 52 x 32.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    // The value the switch begins with
    property bool on: false

    parts: ({
            track: surface((control.indicator as SwitchIndicator).trackItem),
            tap_target: surface(control)
        })
    target: control

    // After the creation, during which a new value is shown without a way to it
    Component.onCompleted: {
        if (scene.sceneState.startsWith("toggle-"))
            Qt.callLater(control.toggle);
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Switch {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        checked: scene.on
        enabled: scene.sceneState !== "disabled"
    }
}
