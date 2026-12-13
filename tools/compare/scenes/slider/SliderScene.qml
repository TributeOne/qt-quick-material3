// SPDX-License-Identifier: BSD-3-Clause

// The scenes slider/*: one slider 240 wide, centered: at rest, hovered, focused, disabled,
// held (the value goes to the middle, where the press is), on its way to a value that is set
// (change-) and while it is being disabled (disabling-). The part tap_target is the slider
// itself, 240 x 48, track the way of its track, 192 x 4.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property real start: 0
    property real steps: 0
    property real secondary: NaN

    parts: ({
            track: surface(way),
            tap_target: surface(control)
        })
    target: control

    // After the creation, during which a new value is shown without a way to it
    Component.onCompleted: {
        if (scene.sceneState.startsWith("change-"))
            Qt.callLater(scene.change);
        else if (scene.sceneState.startsWith("disabling-"))
            Qt.callLater(scene.disable);
    }

    function change() {
        control.value = 1;
    }

    function disable() {
        control.enabled = false;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    Slider {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 240
        value: scene.start
        stepSize: scene.steps > 0 ? 1 / scene.steps : 0
        secondaryTrackValue: scene.secondary
        label: scene.steps > 0 ? Math.round(control.value * 100) : ""
        enabled: scene.sceneState !== "disabled"

        Item {
            id: way

            x: 24
            y: 22
            width: 192
            height: 4
        }
    }
}
