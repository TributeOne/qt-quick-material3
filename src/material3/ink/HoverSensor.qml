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
// A sensor always watches the whole rectangle of its parent and sets its own geometry from
// it: it takes no anchors and no size from its user (an anchors.fill would fight the
// geometry it sets).
//
// hovered is true while a mouse pointer (or a touch pad's pointer) is over the parent and
// no finger lies on it, on every platform. The source shows the hover of a mouse only
// (ink_well.dart:1379-1390, 1461-1462; flutter 3.47.9: rendering/mouse_tracker.dart:302).
// A control's own hovered is no such thing: it becomes true under a touch as well, and
// while a finger is down Qt Quick hovers what lies under it as if the mouse were there. So
// a finger that lies on the parent makes hovered false, also where a mouse rests over it,
// until the finger is lifted.
//
// The sensor is passive. It takes no press, no click and no hover away from the control
// or from what lies below it, and leaves the control's own hovered as it is: it only
// watches the pointers that pass. How:
// - The mouse is watched by a HoverHandler on the parent itself, below the parent's
//   children, where it blocks no hover: an item that lies over another item and handles
//   hover (a HoverHandler of its own, a MouseArea that hovers, a control) takes the hover
//   from the one below, so a hover watcher over the children would take it from a
//   MouseArea or a control among them. On the parent it is still hovered while the
//   pointer is over a child, since a child is inside the parent.
// - The finger is watched by a PointHandler with a passive grab in the sensor's own item,
//   which lies over the parent's children (z: 1) but has no area: it is a line of no
//   width or no height in the middle of the parent, and the handler's margin reaches
//   from there to exactly the parent's edges. It must lie over the children, because a
//   child that takes a touch (a button in a list tile) ends its delivery, and a handler
//   on the parent or below the children does not see that finger; the finger still makes
//   Qt Quick hover the parent as if a mouse were there. It must have no area, because
//   childAt, with which tools find what lies at a point, goes by the bounds of the items
//   and would find the sensor instead of the child below it.
//
// hovered is false while the sensor is disabled; a sensor inside a disabled control is
// disabled with it, and a disabled sensor watches nothing, unless whileDisabled is true: a
// mouse hovers then whatever is disabled (a Tooltip's does so; Qt Quick gives a disabled
// item the hover of a mouse but no touch, so a finger on it is not seen). A sensor without
// a parent is not hovered. The control's hoverEnabled is
// not asked: its default follows the platform's hint for hover effects
// (Application.styleHints.useHoverEffects), which is false on touch platforms, and the
// hover of a mouse is shown there too. A component that is to show no hover sets the
// sensor's enabled to false.
//
// Known limits: the touches are watched one at a time; of two fingers on the parent, the
// one that came first counts, and hovered may come back while the second one is still
// down. A stylus does not hover here (the source lets it, mouse_tracker.dart:302).
Item {
    id: root

    // Whether the mouse is watched while the sensor, or what it is in, is disabled
    property bool whileDisabled: false

    // Whether a mouse pointer is over the parent, no finger lies on it, and the sensor is
    // enabled (or whileDisabled). The watchers are null for a moment when a sensor outlives
    // its parent (that of a Tooltip), whose children they became. The parent is not asked
    // here but by the mouse's enabled: it changes while the watchers go.
    readonly property bool hovered: (root.enabled || root.whileDisabled) && (mouse?.hovered ?? false) && !(finger?.active ?? false)

    // Over the other children of the parent, so that the finger's handler sees a touch
    // before a child that takes it and ends its delivery; it draws nothing and takes no
    // event
    z: 1
    // No area, so that childAt never finds the sensor (see above)
    x: finger.reach
    y: finger.reach
    width: root.parent ? root.parent.width - 2 * finger.reach : 0
    height: root.parent ? root.parent.height - 2 * finger.reach : 0

    // The mouse watcher became a child of the parent with its parent: a sensor that is
    // destroyed before its parent takes it back, to be destroyed with the sensor. A sensor
    // that its owner deletes directly (a Tooltip, which holds it in a property) is half gone
    // when this runs and cannot be a parent any more (Qt 6.11.3: the assignment throws);
    // its watcher stays with the parent then.
    Component.onDestruction: {
        try {
            mouse.parent = root;
        } catch (error) {}
    }

    // The mouse, on the parent below its children, where it takes no hover from them;
    // disabled with the sensor, so that a disabled sensor blocks nothing. It is the parent's
    // only while it watches: a handler, also a disabled one, makes its item accept every
    // mouse button (Qt 6.11.3, QQuickItemPrivate::addPointerHandler()).
    HoverHandler {
        id: mouse

        readonly property bool watches: root.parent !== null && (root.enabled || root.whileDisabled)

        // without a parent it is disabled, which ends its hover
        parent: mouse.watches ? root.parent : root
        enabled: mouse.watches
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }

    // A finger on a touch screen, anywhere on the parent: watched with a passive grab
    // only, which leaves the touch to the control
    PointHandler {
        id: finger

        // Half the shorter side of the parent: the sensor's item lies that far inside
        // every edge, so that one of its sides is 0, and the handler reaches that far
        // beyond it
        readonly property real reach: root.parent ? Math.min(root.parent.width, root.parent.height) / 2 : 0

        margin: finger.reach
        acceptedDevices: PointerDevice.TouchScreen
    }
}
