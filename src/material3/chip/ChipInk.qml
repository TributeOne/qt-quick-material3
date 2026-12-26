// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the highlights and the splash of the InkWell of its
// RawChip (chip.dart, ink_well.dart), in the colors of its ThemeData (theme_data.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The state layers of a ChipContainer, which makes them with the first hover, focus or press.
// Not for apps. The colors and why there are two layers: ChipContainer.qml. The reference TD
// below is theme_data.dart.
//
// They show from their first moment what layers that were there before show: they have their
// size before they are told the state they were made for (begun), so the splash begins at the
// press and at its place.
//
// The splash begins where the pointer is, seen from the container, also where that is above,
// below or beside the container, which cuts it. The chip hands every tap on to the point of
// its middle line (chip.dart:1550-1571), but only the hit test: the splash is given the
// pointer's own place (ink_well.dart:1123-1126, 1254-1266; flutter 3.47.9:
// gestures/tap.dart:722-724) and moves to the container's middle from there
// (ink_ripple.dart:239-244). A press of the keyboard begins in the middle
// (ink_well.dart:1257-1262).
//
// The chip shows the focus also while its delete button has it: the focus of the chip's
// InkWell is that of its node with all that is in it (ink_well.dart:1194-1203, 1457; flutter:
// widgets/focus_scope.dart:689), and the delete button's InkWell is in it.
Item {
    id: root

    required property ChipContainer container
    property bool begun: false

    // The parts, for tests
    readonly property alias stateLayer: stateLayer
    readonly property alias pressLayer: pressLayer

    Component.onCompleted: root.begun = true

    // hovered and focused
    StateLayer {
        id: stateLayer

        anchors.fill: parent
        radius: root.container.radius
        color: root.Theme.dark ? "#ffffff" : "#000000" // TD:563-564
        hoverOpacity: 0.04 // TD:564
        focusOpacity: 0.12 // TD:563
        hovered: root.begun && root.container.hovered
        focused: root.begun && (root.container.control.visualFocus || root.container.deleteFocused)
    }

    // the press
    StateLayer {
        id: pressLayer

        anchors.fill: parent
        radius: root.container.radius
        // highlightColor (TD:597); its alpha is the opacity
        color: root.Theme.dark ? "#40cccccc" : "#66bcbcbc"
        // splashColor (TD:598), for the ripple (ink_well.dart:1132-1135)
        rippleColor: root.Theme.dark ? "#40cccccc" : "#66c8c8c8"
        pressedOpacity: 1
        pressed: root.begun && root.container.control.down
        // the control's place of the press, seen from the container; the middle for the
        // keyboard's (ink_well.dart:1254-1266), which Qt has at the control's middle in
        // whole pixels (Qt 6.11.3: qquickabstractbutton.cpp:116-119, 1245)
        pressX: root.container.keyPress ? root.container.width / 2 : root.container.control.pressX - root.container.x
        pressY: root.container.keyPress ? root.container.height / 2 : root.container.control.pressY - root.container.y
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (!root.container.control.down)
                pressLayer.cancel();
        }

        function onReleased() {
            pressLayer.confirm();
        }

        target: root.container.control
    }
}
