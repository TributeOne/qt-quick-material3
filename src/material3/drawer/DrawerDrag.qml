// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the GestureDetectors of its DrawerController
// (drawer.dart), and from the Flutter framework 3.47.9 (https://github.com/flutter/flutter):
// the horizontal drag of its gesture recognizers (gestures/monodrag.dart) with the slops of
// the pointer kinds (gestures/events.dart, gestures/constants.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The sideways drag that opens and closes a Drawer: the strip at the window's edge and the
// area of an open drawer. Not for apps.
//
// It draws nothing and accepts nothing itself: what lies under it, or over it, has its presses
// until the pointer has gone sideways by the slop of its device, 1 px with a mouse and 18 px
// with a finger or a pen (flutter: gestures/events.dart:2552-2563, gestures/constants.dart:65,
// 103). The way up to there is not counted (gestures/monodrag.dart:801-812). reach takes the
// presses in beyond the item's own box, on every side.
//
// pressed() comes with every press, also one that a button takes; then started(), moved() with
// the way since the last one and ended() with the pointer's velocity to the right, in pixels a
// second, as the source's tracker has it (gesture/pointervelocity.h), or released() for a press
// that was no drag.
Item {
    id: root

    property bool handling: true
    property real reach: 0
    readonly property bool dragging: preciseDrag.active || touchDrag.active

    signal pressed
    signal released
    signal started
    signal moved(delta: real)
    signal ended(velocity: real)

    function grabChanged(handler: DragHandler, transition: int): void {
        if (transition === PointerDevice.GrabPassive) {
            state.dragged = false;
            root.pressed();
        } else if ((transition === PointerDevice.UngrabPassive || transition === PointerDevice.CancelGrabPassive) && !handler.active && !state.dragged)
            root.released();
    }

    function activeChanged(handler: DragHandler): void {
        if (handler.active) {
            state.dragged = true;
            state.lastX = handler.centroid.scenePosition.x;
            root.started();
        } else {
            root.ended(releaseVelocity.x);
        }
    }

    function centroidChanged(handler: DragHandler): void {
        if (!handler.active)
            return;
        const sceneX = handler.centroid.scenePosition.x;
        const delta = sceneX - state.lastX;
        state.lastX = sceneX;
        if (delta !== 0)
            root.moved(delta);
    }

    QtObject {
        id: state

        // The pointer's x in the scene at the last move, and whether its press became a drag
        property real lastX: 0
        property bool dragged: false
    }

    // The press is followed wherever the handlers take it
    Item {
        id: area

        x: -root.reach
        y: -root.reach
        width: root.width + 2 * root.reach
        height: root.height + 2 * root.reach
    }

    ReleaseVelocity {
        id: releaseVelocity

        item: area
        tracker: ReleaseVelocity.Flutter
    }

    // A DragHandler accepts the press of a mouse, and what lies under the item gets none of it;
    // a PointHandler takes that back (Qt 6.11.3: qquickdraghandler.cpp:264-265,
    // qquickpointhandler.cpp:128). Of the handlers of an item the one that is declared first has
    // the event last (qquickitem.cpp:9712), so it has to be this one.
    PointHandler {
        enabled: root.handling
        margin: root.reach
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
    }

    DragHandler {
        id: preciseDrag

        target: null
        enabled: root.handling
        margin: root.reach
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        dragThreshold: 1
        yAxis.enabled: false
        onGrabChanged: transition => root.grabChanged(preciseDrag, transition)
        onActiveChanged: root.activeChanged(preciseDrag)
        onCentroidChanged: root.centroidChanged(preciseDrag)
    }

    DragHandler {
        id: touchDrag

        target: null
        enabled: root.handling
        margin: root.reach
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        dragThreshold: 18
        yAxis.enabled: false
        onGrabChanged: transition => root.grabChanged(touchDrag, transition)
        onActiveChanged: root.activeChanged(touchDrag)
        onCentroidChanged: root.centroidChanged(touchDrag)
    }
}
