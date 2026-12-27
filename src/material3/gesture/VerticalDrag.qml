// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// vertical drag of its gesture recognizers (gestures/monodrag.dart) with the slops of the
// pointer kinds (gestures/events.dart, gestures/constants.dart), and the press and the drag
// as its Scrollable hands them on (widgets/scrollable.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The vertical drag that moves a sheet: the inside of BottomSheet and
// DraggableScrollableSheet, and not an interface for apps; it may change with them at any
// time.
//
//     background: Rectangle {
//         VerticalDrag {
//             onPressed: (x, y) => blocked = !sheet.dragsAt(x, y)
//             onMoved: delta => sheet.moveBy(delta)
//             onEnded: velocity => sheet.settle(velocity)
//         }
//     }
//
// It fills the item it is declared in and takes the presses on it, also those that a child
// above it accepts (a button, a tile): Qt shows a press to the handlers of every item under
// it. It draws nothing and accepts nothing itself.
//
// A press says where it is (pressed, in this item's coordinates); whoever uses the drag
// answers there whether this press may become a drag, by setting blocked. A drag begins
// after the slop of the device (started): 1 px with a mouse or a touchpad, 18 px with a
// finger or a pen (flutter: gestures/events.dart:2552-2563, gestures/constants.dart:65,
// 103). From there every move says how far the pointer went down since the last one
// (moved): the way up to the beginning is not counted (flutter:
// gestures/monodrag.dart:801-812). The end of the drag gives the pointer's velocity
// downward in pixels per second (ended). A press that ends without having become a drag
// says so (released), as the source's recognizer cancels (flutter:
// gestures/monodrag.dart:759-761, 902-906, widgets/scrollable.dart:895-909).
//
// With touchpad, two fingers on a touchpad drag in the same way, with the same signals
// (TouchpadPan, gesture/touchpadpan.h): pressed where the cursor is when they come down,
// started after 18 px.
//
// Known deviations from the source:
// - Without tracked the velocity is Qt's estimate of the pointer's velocity, not the
//   source's least-squares fit over the last 100 ms (flutter:
//   gestures/velocity_tracker.dart), and it counts whatever the distance of the last moves
//   (the source takes the velocity as 0 below 50 px/s or after less than the slop, flutter:
//   gestures/monodrag.dart:942-947); a finger that rests before it lifts keeps the velocity
//   of its last move. With tracked it is that of ReleaseVelocity
//   (gesture/pointervelocity.h), none after a rest of 40 ms. With watching and the tracker
//   ReleaseVelocity.Flutter, trackedVelocity is the source's own, which the modal
//   BottomSheet takes.
// - The slop of a finger, a pen and two fingers on a touchpad is kTouchSlop, 18 px, on
//   every device. A recognizer of the source that is given the gesture settings of the
//   device, as the Scrollable's is (flutter: widgets/scrollable.dart:671, 806), takes the
//   slop that the system tells, which Android does (flutter 3.47.9: engine/src/flutter/shell/
//   platform/android/io/flutter/embedding/android/FlutterView.java:1581), and 18 px
//   elsewhere (settings?.touchSlop ?? kTouchSlop, flutter: gestures/events.dart:2561).
Item {
    id: root

    // Whether a mouse and a touchpad drag too. The source's GestureDetector takes every
    // kind of pointer (flutter: gestures/recognizer.dart:135-142, 294); its Scrollable only
    // the ones of ScrollBehavior.dragDevices, which a mouse is not among
    // (flutter: widgets/scroll_configuration.dart:29-37, 120).
    property bool mouse: true
    // Whether two fingers on a touchpad drag as well (TouchpadPan). In the source they do
    // wherever a finger does: a trackpad is among the dragDevices
    // (flutter: widgets/scroll_configuration.dart:33), and a GestureDetector takes every kind
    // (flutter: widgets/gesture_detector.dart:1564-1568, gestures/recognizer.dart:294).
    property bool touchpad: false
    // Whether the velocity of a finger's release is the tracker's, from the times of the
    // events (ReleaseVelocity), and not Qt's estimate
    property bool tracked: false
    // Whether the tracker follows the presses also while tracked is not set, for one who asks
    // trackedVelocity only at some releases; and which tracker it is: Android's
    // (ReleaseVelocity.Android) or Jetpack Compose's own (ReleaseVelocity.Compose,
    // gesture/composevelocity.h)
    property bool watching: false
    property alias tracker: releaseVelocity.tracker
    // The tracker's velocity of the last release of a mouse, a finger or a pen, in pixels a
    // second, downward positive; it is there when ended() comes. 0 after two fingers on a
    // touchpad, whose velocity ended() tells.
    readonly property alias trackedVelocity: releaseVelocity.y
    // Whether presses are looked at at all
    property bool handling: true
    // The press is on a part that does not drag; set in onPressed
    property bool blocked: false

    signal pressed(x: real, y: real)
    signal released
    signal started
    signal moved(delta: real)
    signal ended(velocity: real)

    // Whether the item at the point of item, or one of its parents in item, is a Flickable
    // that can scroll vertically: one with more content than room. Its interactive is not
    // asked: a scroller other than Qt's own sets it to false on the list that it scrolls.
    function inScrollable(item: Item, x: real, y: real): bool {
        for (let child = item.childAt(x, y); child; child = child.childAt(x, y)) {
            const mapped = child.mapFromItem(item, x, y);
            x = mapped.x;
            y = mapped.y;
            item = child;
            const flickable = child as Flickable;
            if (flickable && flickable.flickableDirection !== Flickable.HorizontalFlick && !(flickable.atYBeginning && flickable.atYEnd))
                return true;
        }
        return false;
    }

    function grabChanged(handler: DragHandler, transition: int, x: real, y: real) {
        if (transition === PointerDevice.GrabPassive) {
            state.dragged = false;
            root.pressed(x, y);
        } else if ((transition === PointerDevice.UngrabPassive || transition === PointerDevice.CancelGrabPassive) && !handler.active && !state.dragged)
            root.released();
    }

    function activeChanged(handler: DragHandler) {
        if (handler.active) {
            state.dragged = true;
            state.lastY = handler.centroid.scenePosition.y;
            // Compose's tracker is fed from here on (gesture/pointervelocity.h)
            releaseVelocity.startDrag();
            root.started();
        } else {
            root.ended(root.tracked ? releaseVelocity.y : handler.centroid.velocity.y);
        }
    }

    function centroidChanged(handler: DragHandler) {
        if (!handler.active)
            return;
        const sceneY = handler.centroid.scenePosition.y;
        const delta = sceneY - state.lastY;
        state.lastY = sceneY;
        root.moved(delta);
    }

    anchors.fill: parent

    QtObject {
        id: state

        // The pointer's y in the scene at the last update. Not the handler's
        // activeTranslation, which counts from the press, where the source counts from the
        // moment the drag begins (flutter: gestures/monodrag.dart:801-812).
        property real lastY: 0
        // The press of the moment became a drag
        property bool dragged: false
    }

    ReleaseVelocity {
        id: releaseVelocity

        item: root.tracked || root.watching ? root : null
    }

    TouchpadPan {
        anchors.fill: parent
        visible: root.touchpad
        enabled: root.handling
        blocked: root.blocked
        onPressed: (x, y) => root.pressed(x, y)
        onReleased: root.released()
        // no press that the tracker follows: the velocity of a release before is none of
        // this pan
        onStarted: {
            releaseVelocity.reset();
            root.started();
        }
        onMoved: delta => root.moved(delta)
        onEnded: velocity => root.ended(velocity)
    }

    // A mouse or a touchpad that is pressed: hit slop 1 (flutter: gestures/constants.dart:103)
    DragHandler {
        id: preciseDrag

        target: null
        enabled: root.handling && root.mouse
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        dragThreshold: 1
        xAxis.enabled: false
        yAxis.enabled: !root.blocked
        onGrabChanged: (transition, point) => root.grabChanged(preciseDrag, transition, point.position.x, point.position.y)
        onActiveChanged: root.activeChanged(preciseDrag)
        onCentroidChanged: root.centroidChanged(preciseDrag)
    }

    // A finger or a pen: hit slop kTouchSlop, 18 (flutter: gestures/constants.dart:65,
    // gestures/events.dart:2552-2563)
    DragHandler {
        id: touchDrag

        target: null
        enabled: root.handling
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        dragThreshold: 18
        xAxis.enabled: false
        yAxis.enabled: !root.blocked
        onGrabChanged: (transition, point) => root.grabChanged(touchDrag, transition, point.position.x, point.position.y)
        onActiveChanged: root.activeChanged(touchDrag)
        onCentroidChanged: root.centroidChanged(touchDrag)
    }
}
