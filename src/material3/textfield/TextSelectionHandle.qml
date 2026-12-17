// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its selection handle (text_selection.dart), and from the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter): the overlay that shows and drags
// it (widgets/text_selection.dart, _SelectionHandleOverlay).
// Copyright 2013 The Flutter Authors (material_ui), Copyright 2014 The Flutter Authors (the
// framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick

// One handle of a selection: the inside of TextSelectionHandles and not for apps. It is as large
// as what takes the finger, a square of kMinInteractiveDimension around the drawn handle
// (flutter: widgets/text_selection.dart:2084-2097; widgets/constants.dart:19), and stands so that
// the drawn handle's anchor is at point (:2111-2114).
//
// A finger or a stylus drags it (:2134-2143). Every other press goes on to what lies below, the
// text above all, into whose line the square reaches: the source's square takes a drag only and
// lets the pointer on to the field (HitTestBehavior.translucent, :2122-2125). Only a press on the
// drawn handle is the handle's, for its tap (text_selection.dart:88), with which the source
// toggles its toolbar (text_field.dart:1493-1497; signal tapped). A long press there stays the
// handle's too, where the source's field would take it.
// The drag begins when the finger has gone kPanSlop (flutter: gestures/constants.dart:76,
// computePanSlop at gestures/events.dart:2566-2577) beside the drawn handle, where the text's
// gestures are in the source's arena too. That is when the source's pan wins there; elsewhere:
// - From the drawn handle, at kTouchSlop (gestures/constants.dart:65): there the overlay hits
//   nothing below the handle (widgets/overlay.dart:1137-1153, rendering/proxy_box.dart:183-192),
//   so the handle's tap and its pan are alone; the tap gives up past kTouchSlop
//   (gestures/recognizer.dart:651-652, :726-727) and the pan wins as the last one
//   (gestures/arena.dart:251-255), which starts it (gestures/monodrag.dart:738-745).
// - From anywhere in the square of the collapsed handle on iOS (eagerDrag), at once: its pan has
//   a touch slop of 1 (widgets/text_selection.dart:2103-2108, :2136-2138), so a pan slop of 2
//   (gestures/gesture_settings.dart:41).
// The source measures the whole distance the finger went, Qt each axis on its own, so a drag
// that goes aslant begins a little later here.
Item {
    id: root

    // The kinds of TextSelectionHandleType (flutter: widgets/text_selection.dart)
    enum Type {
        Left,
        Right,
        Collapsed
    }

    // The editor whose selection it is: a press on the handle is no press outside its field
    // (pressoutside.h)
    property Item selectionOf: null
    property int type: TextSelectionHandle.Right
    property color color
    // Where the anchor goes, in the parent's coordinates
    property point point
    // Whether the end of the selection is in view; else the handle fades out
    property bool inView: true
    // Whether the drag is taken at once, see above
    property bool eagerDrag: false

    // The drawn handle, as large as it is drawn before it is turned
    readonly property Item handleItem: handle

    // The places are in the scene's coordinates
    signal dragStarted(point scenePosition)
    signal dragMoved(point scenePosition)
    signal dragEnded
    // A tap on it, of any kind (text_selection.dart:79-88)
    signal tapped

    // text_selection.dart:110-118
    readonly property point anchor: root.type === TextSelectionHandle.Collapsed ? Qt.point(11, -4) : root.type === TextSelectionHandle.Left ? Qt.point(22, 0) : Qt.point(0, 0)
    // What the square that takes the finger has around the drawn handle
    readonly property real padding: (48 - 22) / 2

    x: root.point.x - root.anchor.x - root.padding
    y: root.point.y - root.anchor.y - root.padding
    // kMinInteractiveDimension, flutter: widgets/constants.dart:19
    width: 48
    height: 48

    // text_selection.dart:17, getHandleSize at :41
    Item {
        id: handle

        x: root.padding
        y: root.padding
        width: 22
        height: 22
        // It fades in when it comes and out and in with the end it stands for, in 150 ms, linearly
        // (flutter: widgets/text_selection.dart:1588, :2033-2047)
        opacity: 0

        Behavior on opacity {
            NumberAnimation {
                duration: 150
            }
        }

        Component.onCompleted: handle.opacity = Qt.binding(() => root.inView ? 1 : 0)

        // The handle's tap, see above
        TapHandler {
            gesturePolicy: TapHandler.WithinBounds

            onTapped: root.tapped()
        }

        // A circle with a square in its top left quarter (text_selection.dart:295-304), which is
        // a square with three corners rounded by half of it. Turned by a quarter for the left
        // handle and by an eighth for a collapsed one, around its middle (:95-104).
        Rectangle {
            anchors.fill: parent
            color: root.color
            radius: 11
            topLeftRadius: 0
            antialiasing: true
            rotation: root.type === TextSelectionHandle.Left ? 90 : root.type === TextSelectionHandle.Collapsed ? 45 : 0
        }
    }

    DragHandler {
        id: drag

        target: null
        // A mouse selects and does not drag a handle (flutter: widgets/text_selection.dart:
        // 2125-2131)
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        // see above: 2, kTouchSlop or kPanSlop
        dragThreshold: root.eagerDrag ? 2 : root.onDrawnHandle(drag.centroid.pressPosition) ? 18 : 36

        onActiveChanged: {
            if (drag.active)
                root.dragStarted(drag.centroid.scenePosition);
            else
                root.dragEnded();
        }
        onCentroidChanged: {
            if (drag.active)
                root.dragMoved(drag.centroid.scenePosition);
        }
    }

    // Whether a place of this item is on the drawn handle
    function onDrawnHandle(place: point): bool {
        return handle.contains(handle.mapFromItem(root, place));
    }
}
