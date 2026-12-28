// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the InkWell around a control (ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The ink that InkOnNeed makes for a control: hover, focus and press over the whole control, with
// the corners InkOnNeed was given, none by default. Not for apps.
//
// The press may have a color of its own, so it is a second layer, as in
// buttons/ButtonContainer.qml.
Item {
    id: root

    required property InkOnNeed ink
    readonly property T.AbstractButton control: root.ink.control as T.AbstractButton
    // The press as the ink shows it, where a finger's is late
    readonly property TapDown tapDown: root.ink.tapDown as TapDown
    readonly property bool down: root.tapDown ? root.tapDown.down : root.control.down

    // The parts, for tests
    readonly property alias stateLayer: stateLayer
    readonly property alias pressLayer: pressLayer

    StateLayer {
        id: stateLayer

        anchors.fill: parent
        radius: root.ink.radius
        color: root.ink.overlayColor
        hoverOpacity: 0.08
        focusOpacity: 0.1
        hovered: root.ink.begun && root.ink.hovered
        focused: root.ink.begun && root.control.visualFocus
    }

    StateLayer {
        id: pressLayer

        anchors.fill: parent
        radius: root.ink.radius
        color: root.ink.pressedColor
        pressedOpacity: 0.1
        pressed: root.ink.begun && root.down
        pressX: root.control.pressX - root.x
        pressY: root.control.pressY - root.y
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            // asked anew: root.down may still say what it was
            if (!(root.tapDown ? root.tapDown.down : root.control.down))
                pressLayer.cancel();
        }

        function onReleased() {
            pressLayer.confirm();
        }

        function onConfirmed() {
            pressLayer.confirm();
        }

        // a TapDown has no released, a control no confirmed
        target: root.tapDown ?? root.control
        ignoreUnknownSignals: true
    }
}
