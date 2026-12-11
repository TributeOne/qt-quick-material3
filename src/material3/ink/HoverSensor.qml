// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the hover of its InkResponse (ink_well.dart), which
// follows a mouse region, and Flutter's mouse tracker, which lets only a pointer that
// hovers make a mouse region hovered (flutter 3.47.9: rendering/mouse_tracker.dart:302).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick

// Whether a control is hovered by a mouse: what the controls of this style show as their
// hovered state. It is put into the control, over all of it, and its hovered is given to
// the state layer:
//
//     T.Button {
//         id: control
//
//         HoverSensor {
//             id: sensor
//             anchors.fill: parent
//         }
//
//         background: Rectangle {
//             StateLayer {
//                 anchors.fill: parent
//                 hovered: sensor.hovered
//                 ...
//             }
//         }
//     }
//
// hovered is true while a mouse pointer (or a touch pad's pointer) is over the item and no
// finger lies on it, on every platform. The source shows the hover of a mouse only
// (ink_well.dart:1379-1390, 1461-1462; flutter 3.47.9: rendering/mouse_tracker.dart:302).
// A control's own hovered is no such thing: it becomes true under a touch as well, and
// while a finger is down Qt Quick hovers what lies under it as if the mouse were there. So
// a finger that lies on the item makes hovered false, also where a mouse rests over it,
// until the finger is lifted.
//
// The sensor is passive. It takes no press, no click and no hover away from the control
// and from what lies below it, and leaves the control's own hovered as it is: it only
// watches the pointers that pass.
//
// hovered is false while the item is disabled; a sensor inside a disabled control is
// disabled with it. The control's hoverEnabled is not asked: its default follows the
// platform's hint for hover effects (Application.styleHints.useHoverEffects), which is
// false on touch platforms, and the hover of a mouse is shown there too. A component that
// is to show no hover sets the sensor's enabled to false.
//
// Known limits: the touches are watched one at a time; of two fingers on the item, the
// one that came first counts, and hovered may come back while the second one is still
// down. A stylus does not hover here (the source lets it, mouse_tracker.dart:302).
Item {
    id: root

    // Whether a mouse pointer is over the item, no finger lies on it, and the item is
    // enabled
    readonly property bool hovered: root.enabled && mouse.hovered && !finger.active

    // Over the other children of the control, so that it sees a touch before a child
    // that takes it (a button in a list tile) and ends its delivery; it draws nothing and
    // takes no event
    z: 1

    HoverHandler {
        id: mouse

        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }

    // A finger on a touch screen: watched with a passive grab only, which leaves the touch
    // to the control
    PointHandler {
        id: finger

        acceptedDevices: PointerDevice.TouchScreen
    }
}
