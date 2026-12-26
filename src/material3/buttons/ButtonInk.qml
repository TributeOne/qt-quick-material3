// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the InkWell of its ButtonStyleButton
// (button_style_button.dart:583-600).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The state layers of a ButtonContainer, which makes them with the first hover, focus or
// press. Not for apps.
//
// They show from their first moment what layers that were there before show: they have their
// size before they are told the state they were made for (begun), so the ripple begins at the
// press and at its place.
Item {
    id: root

    required property ButtonContainer container
    property bool begun: false

    Component.onCompleted: root.begun = true

    // hovered and focused, and the press where it has their color
    StateLayer {
        id: layer

        anchors.fill: parent
        topLeftRadius: root.container.topLeftRadius
        topRightRadius: root.container.topRightRadius
        bottomLeftRadius: root.container.bottomLeftRadius
        bottomRightRadius: root.container.bottomRightRadius
        color: root.container.overlayColor
        hoverOpacity: root.container.hoverOpacity
        focusOpacity: root.container.focusOpacity
        pressedOpacity: root.container.pressedOpacity
        hovered: root.begun && root.container.hovered
        focused: root.begun && root.container.control.visualFocus
        pressed: root.begun && root.container.control.down && !root.container.pressHasOwnColor
        // the control's place of the press, seen from the container
        pressX: root.container.control.pressX - root.container.x
        pressY: root.container.control.pressY - root.container.y
        rippleRect: root.container.rippleRect
    }

    // the press in a color of its own
    StateLayer {
        id: pressLayer

        anchors.fill: parent
        topLeftRadius: root.container.topLeftRadius
        topRightRadius: root.container.topRightRadius
        bottomLeftRadius: root.container.bottomLeftRadius
        bottomRightRadius: root.container.bottomRightRadius
        color: root.container.pressedOverlayColor
        rippleColor: root.container.rippleColor
        pressedOpacity: root.container.pressedOpacity
        pressed: root.begun && root.container.control.down && root.container.pressHasOwnColor
        pressX: root.container.control.pressX - root.container.x
        pressY: root.container.control.pressY - root.container.y
        rippleRect: root.container.rippleRect
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (root.container.control.down)
                return;
            layer.cancel();
            pressLayer.cancel();
        }

        function onReleased() {
            layer.confirm();
            pressLayer.confirm();
        }

        target: root.container.control
    }
}
