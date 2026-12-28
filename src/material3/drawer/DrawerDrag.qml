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
//
// The slop counts sideways, however far the pointer went up or down, as in the source
// (gestures/monodrag.dart:1033). A drag that goes more up or down than sideways begins with the
// first move after 18 px sideways, also with a mouse: until then a list or a control that is
// dragged up and down has taken it. A list that is at its end takes no drag beyond it (Qt 6.11.3:
// qquickflickable.cpp:1261-1270), but the source's has the drag all the same
// (AlwaysScrollableScrollPhysics, widgets/scroll_view.dart:140-147). So a press that goes up or
// down by the slop first, or in the same move, begins no such drag where a Flickable in rivals is
// under it that may be flicked up and down with this device. One with
// Flickable.VerticalFlick counts also when its content fits, as the source's ListView; the
// source's SingleChildScrollView does not then, which is Flickable.AutoFlickIfNeeded here.
//
// Known deviation from the source: a second finger ends the drag, as if the first one had been
// lifted. The source goes on until the last one is: with the latest finger, and on iOS with the
// mean of the outermost ones (widgets/scroll_configuration.dart:127-139,
// gestures/monodrag.dart:450-460). Qt's handler stops when the number of points changes (Qt
// 6.11.3: qquickmultipointhandler.cpp, wantsPointerEvent()); the two rules would need a handler
// of their own.
Item {
    id: root

    property bool handling: true
    property real reach: 0
    // The item that holds what may scroll up and down under the pointer
    required property Item rivals
    readonly property bool dragging: preciseDrag.active || touchDrag.active

    signal pressed
    signal released
    signal started
    signal moved(delta: real)
    signal ended(velocity: real)

    function grabChanged(handler: DragHandler, transition: int): void {
        if (transition === PointerDevice.GrabPassive) {
            state.dragged = false;
            state.far = false;
            state.slants = false;
            state.vertical = false;
            state.scrolls = false;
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
        const sceneX = handler.centroid.scenePosition.x;
        if (!handler.active) {
            // This comes before the handler decides about the same move (Qt 6.11.3:
            // qquickdraghandler.cpp, handlePointerEventImpl())
            const press = handler.centroid.scenePressPosition;
            state.slants = state.far;
            if (!state.far && !state.vertical && Math.abs(handler.centroid.scenePosition.y - press.y) > handler.dragThreshold) {
                state.vertical = true;
                state.scrolls = root.scrollsAt(root.rivals, press, handler === preciseDrag);
            }
            if (!state.scrolls && Math.abs(sceneX - press.x) > 18)
                state.far = true;
            return;
        }
        const delta = sceneX - state.lastX;
        state.lastX = sceneX;
        if (delta !== 0)
            root.moved(delta);
    }

    // Whether a Flickable in the item, at that point of the scene, may be flicked up and down
    // (Qt 6.11.3: qquickflickable.cpp:2895-2904, yflick())
    function scrollsAt(item: Item, at: point, mouse: bool): bool {
        if (item === null || !item.visible || !item.enabled)
            return false;
        const inside = item.contains(item.mapFromItem(null, at));
        if (!inside && item.clip)
            return false;
        const view = item as Flickable;
        if (inside && view !== null && view.interactive && (!mouse || (view.acceptedButtons & Qt.LeftButton))) {
            const content = view.contentItem.height + view.topMargin + view.bottomMargin;
            switch (view.flickableDirection) {
            case Flickable.VerticalFlick:
            case Flickable.HorizontalAndVerticalFlick:
                return true;
            case Flickable.AutoFlickDirection:
                if (Math.abs(content - view.height) >= 1)
                    return true;
                break;
            case Flickable.AutoFlickIfNeeded:
                if (content > view.height)
                    return true;
                break;
            }
        }
        for (const child of item.children) {
            if (root.scrollsAt(child, at, mouse))
                return true;
        }
        return false;
    }

    QtObject {
        id: state

        // The pointer's x in the scene at the last move, and whether its press became a drag
        property real lastX: 0
        property bool dragged: false
        // The press has gone sideways by more than 18 px, and it had already at the move before.
        // With both axes on, Qt's handler begins a drag also when it goes more up or down.
        property bool far: false
        property bool slants: false
        // It has gone up or down by the slop first, and what is under it scrolls that way
        property bool vertical: false
        property bool scrolls: false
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
        yAxis.enabled: state.slants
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
        yAxis.enabled: state.slants
        onGrabChanged: transition => root.grabChanged(touchDrag, transition)
        onActiveChanged: root.activeChanged(touchDrag)
        onCentroidChanged: root.centroidChanged(touchDrag)
    }
}
