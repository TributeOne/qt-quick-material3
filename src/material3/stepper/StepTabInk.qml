// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the InkResponse around a step of its horizontal
// Stepper paints on the Material of the header (stepper.dart, ink_well.dart, ink_ripple.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The ink of one StepTab. Not for apps. It fills the header's surface and not the step, since an
// InkResponse is not contained (stepper.dart:911): the highlights are a circle in the middle of
// the step, and the ripple grows over the header up to its edges. The colors are the theme's, as
// in ListTileBackground.qml.
Item {
    id: root

    // The step, null while others take the places of the steps, and where it is in the header
    required property StepButton tab
    required property rect tabRect

    readonly property alias highlightLayer: highlightLayer
    readonly property alias pressLayer: pressLayer
    readonly property alias rippleLayer: rippleLayer

    // The ink ends with the header (material.dart:622): the circle is higher than one with small
    // icons, and wider than a narrow step at its side
    clip: circle.x < 0 || circle.y < 0 || circle.x + circle.width > root.width || circle.y + circle.height > root.height

    Item {
        id: circle

        // Material.defaultSplashRadius (material.dart:443, ink_highlight.dart:110)
        x: root.tabRect.x + root.tabRect.width / 2 - 35
        y: root.tabRect.y + root.tabRect.height / 2 - 35
        width: 70
        height: 70

        StateLayer {
            id: highlightLayer

            anchors.fill: parent
            radius: Shapes.full
            color: root.Theme.dark ? "#ffffff" : "#000000"
            hoverOpacity: 0.04 // theme_data.dart:564
            focusOpacity: 0.12 // theme_data.dart:563
            hovered: root.tab?.mouseHovered ?? false
            focused: root.tab?.visualFocus ?? false
        }

        StateLayer {
            id: pressLayer

            anchors.fill: parent
            radius: Shapes.full
            color: root.Theme.dark ? "#40cccccc" : "#66bcbcbc" // theme_data.dart:597
            // the ripple is not the circle's
            rippleColor: "#00000000"
            pressedOpacity: 1
            pressed: root.tab?.down ?? false
        }
    }

    StateLayer {
        id: rippleLayer

        anchors.fill: parent
        color: "#00000000"
        rippleColor: root.Theme.dark ? "#40cccccc" : "#66c8c8c8" // theme_data.dart:598
        // it grows to half the diagonal of the step (ink_ripple.dart:43-53)
        rippleRect: root.tabRect
        pressedOpacity: 1
        pressX: root.tabRect.x + (root.tab?.pressX ?? 0)
        pressY: root.tabRect.y + (root.tab?.pressY ?? 0)
        pressed: root.tab?.down ?? false
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (!root.tab.down) {
                pressLayer.cancel();
                rippleLayer.cancel();
            }
        }

        function onReleased() {
            pressLayer.confirm();
            rippleLayer.confirm();
        }

        target: root.tab
    }
}
