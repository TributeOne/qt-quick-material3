// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the hover of its InkResponse (ink_well.dart), which
// follows a mouse region, and Flutter's mouse tracker, which lets only a pointer that
// hovers make a mouse region hovered (flutter 3.47.9: rendering/mouse_tracker.dart:302).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// Whether a control is hovered by a mouse: what the controls of this style show as their
// hovered state. It is put into the control and its hovered is given to the state layer:
//
//     T.Button {
//         id: control
//
//         HoverSensor {
//             id: sensor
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
// A sensor always watches the whole rectangle of its parent, or of the item that target
// names. It has no size and takes no anchors, and it is not visible, so that a layout that is
// its parent gives it no cell.
//
// hovered is true while a mouse pointer (or a touch pad's pointer) is over the parent, on
// every platform, and never for a finger. The source shows the hover of a mouse only
// (ink_well.dart:1379-1390, 1461-1462; flutter 3.47.9: rendering/mouse_tracker.dart:302).
// A control's own hovered is no such thing: while a finger is down, Qt Quick hovers what
// lies under it as if a mouse were there, also the rows that a list brings under the
// finger as it scrolls. So from the moment a finger goes down nothing is hovered until a
// mouse moves again, also where a mouse rests.
//
// The sensor is passive. It takes no press, no click and no hover away from the control
// or from what lies below it, and leaves the control's own hovered as it is: it only
// watches the mouse that passes, with a HoverHandler on the parent itself, below the
// parent's children, where it blocks no hover: an item that lies over another item and
// handles hover (a HoverHandler of its own, a MouseArea that hovers, a control) takes the
// hover from the one below, so a hover watcher over the children would take it from a
// MouseArea or a control among them. On the parent it is still hovered while the pointer
// is over a child, since a child is inside the parent.
//
// hovered is false while the sensor is disabled; a sensor inside a disabled control is
// disabled with it, and a disabled sensor watches nothing. A sensor that is not in its
// target is enabled by itself: it tells of a mouse over a disabled target too, as a Tooltip
// needs it (Qt Quick gives a disabled item the hover of a mouse). A sensor without a target
// is not hovered. The control's hoverEnabled is not asked: its default follows the
// platform's hint for hover effects (Application.styleHints.useHoverEffects), which is false
// on touch platforms, and the hover of a mouse is shown there too. A component that is to
// show no hover sets the sensor's enabled to false.
//
// Known limit: a stylus does not hover here (the source lets it, mouse_tracker.dart:302).
Item {
    id: root

    visible: false

    // The item whose hover this is
    property Item target: root.parent

    // Whether a mouse pointer is over the target and the sensor is enabled. The watcher is
    // null for a moment when a sensor outlives its target (that of a Tooltip), whose child
    // it became. The target is not asked here but by the mouse's enabled: it changes while
    // the watcher goes.
    readonly property bool hovered: root.enabled && !PointerWatch.finger && (mouse?.hovered ?? false)

    // The point of the mouse, in the target's coordinates, while it is hovered: for a target
    // of which a part shows a hover of its own
    readonly property alias point: mouse.point

    // The mouse watcher became a child of the target with its parent: a sensor that is
    // destroyed before its target takes it back, to be destroyed with the sensor. A sensor
    // that its owner deletes directly (a Tooltip, which holds it in a property) is half gone
    // when this runs and cannot be a parent any more (Qt 6.11.3: the assignment throws);
    // its watcher stays with the target then.
    Component.onDestruction: {
        try {
            mouse.parent = root;
        } catch (error) {}
    }

    // The mouse, on the target below its children, where it takes no hover from them;
    // disabled with the sensor, so that a disabled sensor blocks nothing. It is the target's
    // only while it watches: a handler, also a disabled one, makes its item accept every
    // mouse button (Qt 6.11.3, QQuickItemPrivate::addPointerHandler()).
    HoverHandler {
        id: mouse

        readonly property bool watches: root.target !== null && root.enabled

        // without a target it is disabled, which ends its hover
        parent: mouse.watches ? root.target : root
        enabled: mouse.watches
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }
}
