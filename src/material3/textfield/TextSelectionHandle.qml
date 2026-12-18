// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its selection handle (text_selection.dart), and from the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter): the overlay that shows and drags
// it (widgets/text_selection.dart, _SelectionHandleOverlay).
// From Flutter's Cupertino library (the package cupertino_ui 1.1.8,
// https://github.com/flutter/packages): its selection handle of iOS (text_selection.dart).
// Copyright 2013 The Flutter Authors (material_ui, cupertino_ui), Copyright 2014 The Flutter
// Authors (the framework). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt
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
//
// On iOS (cupertino, decision 0024) it is cupertino_ui's handle instead (short reference
// cupertino: cupertino_ui's text_selection.dart): a ball on a bar, as wide as the ball and the
// line, the ball and less 1.5 high (cupertino:17-19, :75-80), in the color of the field's
// cursor, as UIKit tints the handles and the caret alike (native, measured on iOS against
// UITextView), where the source's are CupertinoColors.systemBlue, which is what the source's
// Material theme gives CupertinoTheme's selectionHandleColor (material_ui:
// theme_data.dart:3098-3111; cupertino_ui: theme.dart:23-35, :271; colors.dart:135-141). The
// start has the ball above the line, the end below it (turned by a half, cupertino:132-146); a
// collapsed one is drawn as nothing and still takes a drag (cupertino:147-150). The square that
// takes the finger is at least 48 high around it (flutter: widgets/text_selection.dart:
// 2084-2097). Native, measured on iOS against UITextView (decision 0024), and not the source's: the
// ball is 16.7 across, where the source's is 12; the area that takes the finger reaches 26 to
// the sides of the ball's middle (the source's 24) and 37 below the end's ball, in a field of
// one line not below the field; the ball is not drawn while its handle is dragged; the start's
// ball's middle is 5 above its line and the end's 5.7 below it, whose bar begins 1 above it. The shading
// of the native ball is not ported. Its handle does not take taps (cupertino:119): a press on the drawn handle is the
// handle's alone, where the source's overlay hits the painted handle and nothing below it, and
// its pan, alone in the arena, wins at once and begins the drag with the press
// (gestures/arena.dart:251-255, gestures/monodrag.dart:738-745), without a slop. The rest of the
// square is as above.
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
    // cupertino_ui's handle of iOS, see above, and the height of a line it is drawn for
    property bool cupertino: false
    property real lineHeight: 0

    // The drawn handle, as large as it is drawn before it is turned
    readonly property Item handleItem: handle

    // The places are in the scene's coordinates
    signal dragStarted(point scenePosition)
    signal dragMoved(point scenePosition)
    signal dragEnded
    // A tap on it, of any kind (text_selection.dart:79-88)
    signal tapped

    // The drawn handle's size: text_selection.dart:17, getHandleSize at :41; cupertino's
    // getHandleSize (cupertino:75-80) with _kSelectionHandleRadius and
    // _kSelectionHandleOverlap (cupertino:17-19). The knob of iOS: native, measured on iOS
    // against UITextView, 16.7 across where the source has a radius of 6 (cupertino:19); the bar
    // stays 2 wide
    readonly property real ballRadius: 16.7 / 2
    readonly property real overlap: 1.5
    // Where the knobs of iOS stand against the line, and the end's bar above it: native,
    // measured on iOS against UITextView, the same at 12, 16 and 24 pt: the start's knob's middle
    // 5 above the line's top, its bar down to the line's bottom; the end's bar from 1 above the
    // line's top, its knob's middle 5.7 below the line's bottom. The source's bar is the line
    // and the ball less 1.5 long, from the ball (cupertino:75-80, :157-180).
    readonly property real startKnobAbove: 5
    readonly property real endKnobBelow: 5.7
    readonly property real endBarAbove: 1
    readonly property size handleSize: {
        if (!root.cupertino)
            return Qt.size(22, 22);
        const width = 2 * root.ballRadius;
        if (root.type === TextSelectionHandle.Left)
            return Qt.size(width, root.ballRadius + root.startKnobAbove + root.lineHeight);
        if (root.type === TextSelectionHandle.Right)
            return Qt.size(width, root.endBarAbove + root.lineHeight + root.endKnobBelow + root.ballRadius);
        return Qt.size(width, root.lineHeight + 2 * root.ballRadius - root.overlap);
    }
    // The point of the drawn handle that is put on point: text_selection.dart:110-118;
    // cupertino's getHandleAnchor (cupertino:157-180)
    readonly property point anchor: {
        if (root.cupertino) {
            if (root.type === TextSelectionHandle.Left)
                return Qt.point(root.handleSize.width / 2, root.handleSize.height);
            if (root.type === TextSelectionHandle.Right)
                return Qt.point(root.handleSize.width / 2, root.endBarAbove + root.lineHeight);
            return Qt.point(root.handleSize.width / 2, root.lineHeight + (root.handleSize.height - root.lineHeight) / 2);
        }
        return root.type === TextSelectionHandle.Collapsed ? Qt.point(11, -4) : root.type === TextSelectionHandle.Left ? Qt.point(22, 0) : Qt.point(0, 0);
    }
    // What the square that takes the finger has around the drawn handle: at least
    // kMinInteractiveDimension (flutter: widgets/constants.dart:19) each way
    // (widgets/text_selection.dart:2084-2097). On iOS: native, measured on iOS against
    // UITextView, 26 to either side of the knob's middle, and below the end's knob 37 (34 yes,
    // 40 no measured; the middle taken); not below hitBottom (the bottom of a field of one
    // line's box, which bounds the native one)
    readonly property real reachSideways: 26
    readonly property real reachBelowKnob: 37
    property real hitBottom: Infinity
    readonly property real padding: root.cupertino ? Math.max(0, root.reachSideways - root.handleSize.width / 2) : Math.max(0, (48 - root.handleSize.width) / 2)
    readonly property real paddingY: Math.max(0, (48 - root.handleSize.height) / 2)
    readonly property real paddingBottom: {
        let bottom = root.paddingY;
        if (root.cupertino && root.type === TextSelectionHandle.Right)
            bottom = Math.max(bottom, root.reachBelowKnob - root.ballRadius);
        // the room below the drawn handle within hitBottom, in the parent
        const handleBottom = root.point.y - root.anchor.y + root.handleSize.height;
        return root.cupertino ? Math.max(0, Math.min(bottom, root.hitBottom - handleBottom)) : bottom;
    }
    // The knob of iOS is not drawn while its handle is dragged: only the bar and the loupe:
    // native, measured on iOS against UITextView; the source keeps it
    readonly property bool dragged: root.pressDrag || drag.active
    // A press on the drawn handle of iOS began a drag, see above
    property bool pressDrag: false

    x: root.point.x - root.anchor.x - root.padding
    y: root.point.y - root.anchor.y - root.paddingY
    width: root.handleSize.width + 2 * root.padding
    height: root.handleSize.height + root.paddingY + root.paddingBottom

    Item {
        id: handle

        x: root.padding
        y: root.paddingY
        width: root.handleSize.width
        height: root.handleSize.height
        // It fades in when it comes and out and in with the end it stands for, in 150 ms, linearly
        // (flutter: widgets/text_selection.dart:1588, :2033-2047)
        opacity: 0

        Behavior on opacity {
            NumberAnimation {
                duration: 150
            }
        }

        Component.onCompleted: handle.opacity = Qt.binding(() => root.inView ? 1 : 0)

        // The handle's tap, see above; on iOS the press that begins the drag, which a collapsed
        // handle, drawn as nothing, does not take
        TapHandler {
            id: press

            enabled: !root.cupertino || root.type !== TextSelectionHandle.Collapsed
            gesturePolicy: TapHandler.WithinBounds

            onTapped: {
                if (!root.cupertino)
                    root.tapped();
            }
            onPressedChanged: root.drawnPressed(press.pressed, press.point.scenePosition)
        }

        // A circle with a square in its top left quarter (text_selection.dart:295-304), which is
        // a square with three corners rounded by half of it. Turned by a quarter for the left
        // handle and by an eighth for a collapsed one, around its middle (:95-104).
        Rectangle {
            visible: !root.cupertino
            anchors.fill: parent
            color: root.color
            radius: 11
            topLeftRadius: 0
            antialiasing: true
            rotation: root.type === TextSelectionHandle.Left ? 90 : root.type === TextSelectionHandle.Collapsed ? 45 : 0
        }

        // cupertino's _CupertinoTextSelectionHandlePainter (cupertino:26-55): a ball and a bar
        // 2 wide, the start's ball at the top and its bar from the ball's middle to the bottom,
        // the end's bar from the top to its ball at the bottom, where the native ones are (see
        // above)
        Item {
            visible: root.cupertino && root.type !== TextSelectionHandle.Collapsed
            anchors.fill: parent

            Rectangle {
                visible: !root.dragged
                y: root.type === TextSelectionHandle.Left ? 0 : parent.height - 2 * root.ballRadius
                width: 2 * root.ballRadius
                height: 2 * root.ballRadius
                radius: root.ballRadius
                color: root.color
                antialiasing: true
            }

            Rectangle {
                x: root.ballRadius - 1
                y: root.type === TextSelectionHandle.Left ? root.ballRadius : 0
                width: 2
                height: Math.max(0, parent.height - root.ballRadius)
                color: root.color
            }
        }
    }

    DragHandler {
        id: drag

        target: null
        // A mouse selects and does not drag a handle (flutter: widgets/text_selection.dart:
        // 2125-2131)
        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
        // see above: 2, kTouchSlop or kPanSlop; from the drawn handle of iOS any move, the drag
        // having begun with the press
        dragThreshold: root.eagerDrag ? 2 : root.onDrawnHandle(drag.centroid.pressPosition) ? (root.cupertino ? 0 : 18) : 36

        onActiveChanged: {
            if (drag.active) {
                if (!root.pressDrag)
                    root.dragStarted(drag.centroid.scenePosition);
            } else {
                root.pressDrag = false;
                root.dragEnded();
            }
        }
        onCentroidChanged: {
            if (drag.active)
                root.dragMoved(drag.centroid.scenePosition);
        }
    }

    // The press on iOS's drawn handle begins the drag; its release without a move ends it. Its
    // end waits for the drag that takes the finger over from it (Qt.callLater), which ends it
    // then.
    function drawnPressed(pressed: bool, scenePosition: point) {
        if (!root.cupertino)
            return;
        if (pressed && !drag.active) {
            root.pressDrag = true;
            root.dragStarted(scenePosition);
        } else if (!pressed && root.pressDrag) {
            Qt.callLater(root.pressReleased);
        }
    }

    function pressReleased() {
        if (!root.pressDrag || drag.active)
            return;
        root.pressDrag = false;
        root.dragEnded();
    }

    // Whether a place of this item is on the drawn handle
    function onDrawnHandle(place: point): bool {
        return handle.contains(handle.mapFromItem(root, place));
    }
}
