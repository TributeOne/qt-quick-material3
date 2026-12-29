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
//
// Their corners are the container's. Where the container's shape is on its way to another one
// (ButtonContainer.shapeMotion) they are those of the shape it goes to, at once: the source's
// InkWell is given the shape of the button's state as its customBorder, not the one its
// Material shows on the way (button_style_button.dart:596, 631). Corners that are not the
// container's own to show (ButtonParts.ownsShape()) are what they are.
//
// The ripple of a toggle button keeps the color it began with: the source's splash has the
// overlay color of the moment of the press (ink_well.dart:1132-1135, 1158), and the click
// that selects the button gives it another one while the ripple still runs. Hover and focus
// have the color of the moment. That holds for the label buttons that can be toggle buttons
// (ButtonContainer.toggles) and for every button in its Material 3 Expressive form, so for an
// IconButton of that level; the ripple of an IconButton of Material 3 follows the button's
// color while it runs, as it did before that level came.
Item {
    id: root

    required property ButtonContainer container
    property bool begun: false
    // Whether the corners are those of the container's shape and not the ones it shows
    readonly property bool ofShape: root.container.shapeMotion !== null && ButtonParts.ownsShape(root.container)
    // ButtonStyle.overlayColor as it was when the press began
    property color splashColor: "#00000000"

    Component.onCompleted: {
        root.splashColor = root.container.overlayColor;
        root.begun = true;
    }

    // hovered and focused, and the press where it has their color
    StateLayer {
        id: layer

        anchors.fill: parent
        topLeftRadius: root.ofShape ? root.container.shape : root.container.topLeftRadius
        topRightRadius: root.ofShape ? root.container.shape : root.container.topRightRadius
        bottomLeftRadius: root.ofShape ? root.container.shape : root.container.bottomLeftRadius
        bottomRightRadius: root.ofShape ? root.container.shape : root.container.bottomRightRadius
        color: root.container.overlayColor
        rippleColor: root.container.toggles || root.container.expressive ? root.splashColor : root.container.overlayColor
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
        topLeftRadius: root.ofShape ? root.container.shape : root.container.topLeftRadius
        topRightRadius: root.ofShape ? root.container.shape : root.container.topRightRadius
        bottomLeftRadius: root.ofShape ? root.container.shape : root.container.bottomLeftRadius
        bottomRightRadius: root.ofShape ? root.container.shape : root.container.bottomRightRadius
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
            if (root.container.control.down) {
                root.splashColor = root.container.overlayColor;
                return;
            }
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
