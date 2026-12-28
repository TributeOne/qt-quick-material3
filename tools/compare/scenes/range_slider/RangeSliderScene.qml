// SPDX-License-Identifier: BSD-3-Clause

// The scenes range_slider/*: one range slider 240 wide, centered: at rest, hovered, focused
// (the first thumb), disabled, held (the press is in the middle, so the second thumb goes
// there), on its way to values that are set (change-) and while it is being disabled
// (disabling-). The part tap_target is the slider itself, 240 x 48, track the way of its
// track, 192 x 4, label_start and label_end the lines in the value indicators.

import QtQuick
import Material3
import Material3Compare

Scene {
    id: scene

    property real start: 0
    property real end: 1
    property real steps: 0

    readonly property RangeSliderValueIndicators indicators: control.valueIndicatorsItem as RangeSliderValueIndicators

    parts: scene.indicators && scene.sceneState.startsWith("pressed-") ? {
        track: surface(way),
        tap_target: surface(control),
        label_start: text(scene.indicators.firstItem.labelItem),
        label_end: text(scene.indicators.secondItem.labelItem)
    } : {
        track: surface(way),
        tap_target: surface(control)
    }
    target: control

    // After the creation, during which new values are shown without a way to them
    Component.onCompleted: {
        if (scene.sceneState.startsWith("change-"))
            Qt.callLater(scene.change);
        else if (scene.sceneState.startsWith("disabling-"))
            Qt.callLater(scene.disable);
    }

    function change() {
        control.setValues(0.4, 1);
    }

    function disable() {
        control.enabled = false;
    }

    Rectangle {
        anchors.fill: parent
        color: scene.Theme.colorScheme.surface
    }

    RangeSlider {
        id: control

        anchors.alignWhenCentered: false
        anchors.centerIn: parent
        width: 240
        first.value: scene.start
        second.value: scene.end
        stepSize: scene.steps > 0 ? 1 / scene.steps : 0
        startLabel: scene.steps > 0 ? Math.round(control.first.value * 100) : ""
        endLabel: scene.steps > 0 ? Math.round(control.second.value * 100) : ""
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
