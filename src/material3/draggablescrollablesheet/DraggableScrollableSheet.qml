// SPDX-License-Identifier: BSD-3-Clause
// Derived from the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the
// DraggableScrollableSheet of its widgets library with its DraggableScrollableController
// (widgets/draggable_scrollable_sheet.dart), and the drag of the Scrollable that moves it
// (widgets/scrollable.dart, widgets/scroll_activity.dart, widgets/scroll_configuration.dart,
// widgets/scroll_physics.dart, widgets/scroll_position.dart,
// widgets/scroll_position_with_single_context.dart).
// Copyright 2014 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// A sheet at the bottom of its room that a finger drags between sizes: the widget of the
// framework that Material's standard bottom sheet stands on: the Scaffold listens to its
// notifications and resets it (scaffold.dart:2529-2563, 3581-3593, 3625-3626;
// docs/decisions/0031). It draws nothing itself.
//
//     DraggableScrollableSheet {
//         id: sheet
//
//         anchors.fill: parent
//         initialChildSize: 0.1
//         minChildSize: 0.1
//         snap: true
//
//         Rectangle {
//             width: sheet.availableWidth
//             height: sheet.availableHeight
//         }
//     }
//
// References without a file mean flutter: widgets/draggable_scrollable_sheet.dart.
//
// Properties, with the names and defaults of the widget (:306-312). Sizes are shares of the
// room's height, from 0 to 1.
// - initialChildSize: the size at the beginning (default 0.5). A new value moves the sheet
//   only as long as it has not changed, neither by a drag nor by animateTo or jumpTo
//   (:322-330, 534-546, 636-640).
// - minChildSize, maxChildSize: the ends between which the sheet is dragged (defaults 0.25
//   and 1.0). New ends keep a sheet that has changed within them.
// - expand: the sheet fills its room, and its child lies at the bottom of it (default
//   true). Without it the sheet is only as high as its child (:716-721).
// - snap: after a drag the sheet goes on to one of its snap sizes (default false).
// - snapSizes: sizes to snap to between the ends, in rising order; the ends are among the
//   snap sizes always (:370-387, 680-688).
// - snapAnimationDuration: the milliseconds a snap takes; 0, the default, is the source's
//   null: the snap has the velocity of the release, at least 1600 px/s (:389-393,
//   1139-1148, 1156).
// The source asserts 0 <= minChildSize <= initialChildSize <= maxChildSize <= 1 and snap
// sizes that rise within the ends (:316-320, 669-679); here nothing checks them.
//
// From the source's DraggableScrollableController (:68-245), which is no type of its own
// here:
// - size, pixels (read-only): the size of the moment and the height in pixels that goes
//   with it (:80-89). sizeChanged() stands for the source's listeners and its
//   DraggableScrollableNotification. Its handler finds the new size; pixels and
//   availableHeight follow after the handlers and are still those of the size before. The
//   handler may call jumpTo(), reset() and animateTo(): the sheet then has the size it was
//   last given, and an animation begun there runs.
// - animateTo(size, duration, easing): moves the sheet to the size, kept within the ends,
//   in the milliseconds (above 0) along the curve, a list as those of Easings (:133-165).
// - jumpTo(size): the same at once (:179-191).
// - reset(): back to initialChildSize, as a sheet that has neither changed nor been
//   dragged: it follows a new initial size again and does not snap (:194-197, 833-844). It
//   ends an animation, not a snap or a drag.
// animateTo and jumpTo end a snap and an animation that run, and the sheet does not snap
// after them: snapping follows drags only (:126-127, 143-145, 177-178). They end a drag as
// well: the finger that is down moves nothing more and its lift does nothing, until it has
// come down again (position.goIdle(), :142, 184; flutter:
// widgets/scroll_position_with_single_context.dart:113-126, widgets/scrollable.dart:882-893,
// 911-917). A finger that is down without having dragged yet may still begin a drag.
//
// Place and size (build(), :710-726). The room is what the sheet is given: with expand its
// own box, which is its parent's unless the app sizes it; without expand its parent's
// height, of which the sheet takes its size as its implicitHeight, so the parent must not
// take its height from the sheet. The child's box is as wide as the sheet and size times
// the room high, at the sheet's bottom. The content is the sheet's children; the sheet
// gives it its width as availableWidth and its height as availableHeight.
//
// Dragging. A finger or a pen drags the sheet, after 18 px, from anywhere on the child's
// box (VerticalDrag), and so do two fingers on a touchpad with the cursor over it, which
// Qt tells on macOS (TouchpadPan); a pressed mouse does not, as the source's Scrollable
// takes drags only from its ScrollBehavior.dragDevices (flutter: widgets/scrollable.dart:
// 792, 807, widgets/scroll_configuration.dart:29-37, 120). The sheet follows the finger between its
// ends, stops there, and follows again with the first move back (:592, 905-914). A drag
// that moves the sheet ends an animation of animateTo (:572-575).
//
// The end of a drag (goBallistic, :939-1011). Without snap the sheet stays. With snap it
// goes to a snap size (_SnappingSimulation, :1129-1212): a finger that lifts no faster than
// the smallest fling velocity, below which a drag ends without a velocity (flutter:
// gestures/monodrag.dart:942-960), sends it to the nearer of the two snap sizes around it, a
// faster one to the next in its direction. The smallest and the largest fling velocity are
// those of the scroll physics of Theme.platform, as the source's Scrollable takes them
// (flutter: widgets/scrollable.dart:800-802, widgets/scroll_configuration.dart:243-256): 50
// and 8000 px/s, on iOS 100 and 8000 px/s, on macOS 100 and 64000 px/s
// (DraggableSheetExtent.flingVelocity()). It ends exactly on the snap size
// (:992-998). A press on the child's box holds a snap that runs, and lifting the finger
// without a drag lets the sheet snap again (flutter: widgets/scrollable.dart:863-866,
// 895-909, widgets/scroll_activity.dart:238-241; :896-902). Turning snap on or changing
// snapSizes snaps a sheet that was dragged (:757-773), and ends a drag as animateTo does:
// the source's goBallistic gives the drag up whether the sheet then snaps or not (:946-948;
// flutter: widgets/scroll_position_with_single_context.dart:113-126, 148-157).
//
// A sheet at rest whose box changes, because its room or its ends did, snaps if it was
// dragged and is on no snap size. So does one whose snap ends beside its snap size: a snap
// runs in the pixels it began with, and a room that changes meanwhile leaves it there. In
// the source the list in the sheet asks its position to settle whenever its dimensions
// change while it is idle, which it is from the end of a snap (flutter:
// widgets/scroll_activity.dart:181-188, widgets/scroll_position.dart:733-737; :927, 940-946,
// 999). A room without a height has no pixels to snap in; the sheet snaps when it has one
// again.
//
// A drag that begins on a Flickable in the sheet that can scroll vertically is the
// Flickable's, as in BottomSheet and by the same rule (VerticalDrag.inScrollable). A drag
// that begins on a button or a tile moves the sheet and does not press it.
//
// A mouse wheel does not move the sheet. In the source it scrolls the list in the sheet
// and never the sheet, and a list with nothing to scroll does not take it (flutter:
// widgets/scrollable.dart:954-965, widgets/scroll_position_with_single_context.dart:
// 210-236); here it reaches what the app puts into the sheet. So do two fingers on a
// touchpad over a Flickable that can scroll: they are the Flickable's.
//
// For assistive technology the sheet is nothing of its own, as in the source, which gives
// it no semantics: what the app puts into it is read.
//
// Known deviations from the source:
// - The source's sheet is moved by the scroll position of a list in it, which the builder
//   gets as a ScrollController: the list grows the sheet to its largest size, scrolls
//   then, and shrinks the sheet again once it is back at its top (:876, 905-914, 940-945).
//   Here the sheet and a list in it are not coupled: any drag on the child's box that does
//   not begin on a Flickable that can scroll moves the sheet, as a list with nothing to
//   scroll does in the source (:816), and a Flickable that can scroll keeps its drags at
//   every size of the sheet. Nor does such a list overscroll when the sheet is dragged
//   past an end.
// - Without snap the source lets the sheet coast after a fast release
//   (ClampingScrollSimulation, :960-969). Here it stays where the drag ends.
// - The velocity at the end of a drag is the least-squares fit of Android's velocity
//   tracker over the last 100 ms (ReleaseVelocity, gesture/pointervelocity.h), none after a
//   rest of 40 ms, which is what the source's VelocityTracker does too (flutter:
//   gestures/velocity_tracker.dart:142-145); they differ with fewer than three moves, where
//   the source has no velocity. On iOS and macOS the source's Scrollable takes another
//   estimate of the last moves (flutter: widgets/scroll_configuration.dart:213-225). And the
//   source wants a fling to have gone farther than the slop within those moves (flutter:
//   gestures/monodrag.dart:942-947), which is not asked here.
// - Two fingers on a touchpad drag the sheet only where Qt tells the begin and the end of
//   their scroll, which is macOS (Qt 6.11, QWheelEvent::phase()); the source takes them on
//   every desktop. Their velocity is the tracker's as a finger's is. When they lift in the
//   move, the first event of the system's momentum still moves the sheet (TouchpadPan).
// - A finger drags after kTouchSlop, 18 px, on every device. The source's Scrollable reads
//   the slop of the device from the system where it tells one, which is Android (flutter:
//   gestures/events.dart:2561, widgets/scrollable.dart:671, 806), and falls back to 18.
// - The source asks a sheet at rest to settle when the dimensions of the list in it change;
//   here the sheet's own box stands for them, and each change of the room or of the ends
//   asks, where the source asks once, at the layout after all of them.
// - On iOS the source's drag waits for 3.5 px more after a rest and carries the velocity of
//   a fling it catches (flutter: widgets/scroll_physics.dart:796-804,
//   widgets/scroll_activity.dart:334-394, 430-440). Not here.
// - A press on a part of the child's box that is no list holds a snap as one on a list
//   does; in the source only the Scrollable hears presses.
// - Not ported: shouldCloseOnMinExtent (:403), DraggableScrollableActuator (:1035;
//   StandardBottomSheet, for which the source has it, calls reset() itself),
//   DraggableScrollableNotification (:434; sizeChanged() stands
//   for it), the controller as a class with isAttached, sizeToPixels and pixelsToSize
//   (:92-109), the builder and its ScrollController.
Item {
    id: control

    property real initialChildSize: 0.5 // :306
    property real minChildSize: 0.25 // :307
    property real maxChildSize: 1.0 // :308
    property bool expand: true // :309
    property bool snap: false // :310
    property list<real> snapSizes // :311
    // :312, null
    property int snapAnimationDuration: 0
    default property alias contentData: contentBox.data

    // DraggableScrollableController.size and pixels (:80-89). The size is the extent's own
    // value and no binding to it: what hears sizeChanged() may move the sheet in it, as the
    // Scaffold resets its bottom sheet from the sheet's notification (:591-605, 833-844;
    // scaffold.dart:2529-2546), and a binding that is told of a new value while it tells
    // its own keeps the old one, as a binding loop. As the extent's own value it is also
    // told only when it changes: a sheet made at the default initial size, 0.5, emits no
    // sizeChanged() when it is made, where a binding would emit one for its first value. A
    // sheet made at another initial size emits it once.
    readonly property alias size: extent.size
    readonly property real pixels: DraggableSheetExtent.sizeToPixels(extent.size, extent.availablePixels, control.maxChildSize)
    readonly property real availableWidth: contentBox.width
    readonly property real availableHeight: contentBox.height

    // DraggableScrollableController.animateTo (:133-165)
    function animateTo(size: real, duration: int, easing: list<real>): void {
        sizeRun.stop();
        // :142
        extent.goIdle();
        // no snap until the next drag (:143-145)
        extent.hasDragged = false;
        extent.hasChanged = true;
        sizeRun.from = extent.size;
        sizeRun.to = DraggableSheetExtent.clampedSize(size, control.minChildSize, control.maxChildSize);
        sizeRun.duration = duration;
        sizeRun.easing.bezierCurve = easing;
        sizeRun.restart();
    }

    // DraggableScrollableController.jumpTo (:179-191)
    function jumpTo(size: real): void {
        sizeRun.stop();
        // :184
        extent.goIdle();
        extent.hasDragged = false;
        extent.hasChanged = true;
        extent.updateSize(size);
    }

    // DraggableScrollableController.reset (:194-197, 833-844). The source also scrolls the
    // list in the sheet back to its top (:840-842).
    function reset(): void {
        // extent._cancelActivity (:834)
        sizeRun.stop();
        extent.hasDragged = false;
        extent.hasChanged = false;
        extent.updateSize(control.initialChildSize);
    }

    // SizedBox.expand around the child's box, or the box alone (:716-721)
    implicitWidth: control.parent ? control.parent.width : 0
    implicitHeight: control.expand ? (control.parent ? control.parent.height : 0) : contentBox.height

    onInitialChildSizeChanged: extent.replace()
    onMinChildSizeChanged: {
        extent.replace();
        extent.applyNewDimensions();
    }
    onMaxChildSizeChanged: {
        extent.replace();
        extent.applyNewDimensions();
    }
    onSnapChanged: extent.snapReplaced()
    onSnapSizesChanged: extent.snapReplaced()
    Component.onCompleted: extent.replace()

    // _DraggableSheetExtent (:499-646)
    QtObject {
        id: extent

        property real size: 0.5
        // The user has dragged the sheet since it was last moved by a function: it snaps
        property bool hasDragged: false
        // The sheet has been moved at all: a new initial size does not move it (:534-546)
        property bool hasChanged: false
        // A press holds the sheet, and a drag moves it: the Scrollable's _hold and _drag
        // (flutter: widgets/scrollable.dart:860-861)
        property bool held: false
        property bool dragging: false
        // constraints.biggest.height (:715): the room
        readonly property real roomHeight: control.expand ? control.height : (control.parent ? control.parent.height : 0)
        readonly property real availablePixels: DraggableSheetExtent.availablePixels(control.maxChildSize, extent.roomHeight)

        // _impliedSnapSizes (:668-689). Asked when they are needed and no binding: a new
        // end asks for them in its own handler, before a binding has heard of it.
        function impliedSnapSizes(): var {
            return DraggableSheetExtent.impliedSnapSizes(control.snapSizes, control.minChildSize, control.maxChildSize);
        }

        // copyWith (:620-645)
        function replace() {
            extent.size = DraggableSheetExtent.replacedSize(extent.size, extent.hasChanged, control.initialChildSize, control.minChildSize, control.maxChildSize);
        }

        // position.goIdle() (flutter: widgets/scroll_position_with_single_context.dart:
        // 113-126, 134-137): the new activity ends a snap (:896-902) and disposes a hold and
        // a drag, of which the Scrollable then knows no more (flutter:
        // widgets/scroll_activity.dart:243-247, 450-455, widgets/scrollable.dart:911-917)
        function goIdle() {
            snapRun.stop();
            extent.held = false;
            extent.dragging = false;
        }

        // _replaceExtent, snap or snapSizes have changed (:757-773). goBallistic gives a
        // drag up when it snaps (:946-948) and when it does not, where it makes the position
        // idle (flutter: widgets/scroll_position_with_single_context.dart:148-157).
        function snapReplaced() {
            if (!control.snap)
                return;
            extent.dragging = false;
            extent.goBallistic(0);
        }

        // IdleScrollActivity.applyNewDimensions (flutter: widgets/scroll_activity.dart:
        // 181-188): the list's box has changed while nothing holds or moves the sheet
        function applyNewDimensions() {
            if (!extent.held && !extent.dragging && !snapRun.running)
                extent.goBallistic(0);
        }

        // _handleDragCancel and _handleDragEnd (flutter: widgets/scrollable.dart:888-909):
        // nothing once the hold or the drag is disposed
        function holdCanceled() {
            if (!extent.held)
                return;
            extent.held = false;
            extent.goBallistic(0);
        }

        function dragEnded(velocity: real) {
            if (!extent.dragging)
                return;
            extent.dragging = false;
            extent.goBallistic(velocity);
        }

        // :591-605
        function updateSize(newSize: real) {
            extent.size = DraggableSheetExtent.clampedSize(newSize, control.minChildSize, control.maxChildSize);
        }

        // :572-584. The delta is in pixels, upward positive.
        function addPixelDelta(delta: real) {
            // _cancelActivity: the animation of animateTo
            sizeRun.stop();
            extent.hasDragged = true;
            extent.hasChanged = true;
            if (extent.availablePixels === 0)
                return;
            extent.updateSize(extent.size + DraggableSheetExtent.pixelsToSize(delta, extent.availablePixels, control.maxChildSize));
        }

        // _getCurrentSnapSize (:918-923); NaN for none
        function currentSnapSize(): real {
            const tolerance = DraggableSheetExtent.toleranceDistance(control.Screen.devicePixelRatio);
            return DraggableSheetExtent.currentSnapSize(extent.size, extent.impliedSnapSizes(), DraggableSheetExtent.pixelsToSize(tolerance, extent.availablePixels, control.maxChildSize));
        }

        // :939-1011, for a list at its top. The velocity is upward positive, as the
        // source's is the scroll's (flutter: widgets/scroll_activity.dart:419-441).
        function goBallistic(velocity: real) {
            // _shouldSnap (:927)
            const shouldSnap = control.snap && extent.hasDragged && isNaN(extent.currentSnapSize());
            if (!DraggableSheetExtent.settlesOnRelease(velocity, shouldSnap, control.maxChildSize <= extent.size))
                return;
            // the source coasts here (:960-969), see the known deviations
            if (!control.snap)
                return;
            ballistic.start(velocity);
        }
    }

    // The snap on its way (:950-959, 971-1010)
    QtObject {
        id: ballistic

        // of the release
        property real releaseVelocity: 0
        // of the simulation
        property real position: 0
        property real target: 0
        property real velocity: 0
        property real lastPosition: 0
        // the milliseconds it has run
        property real time: 0

        function start(released: real) {
            snapRun.stop();
            const position = control.pixels;
            const pixelSnapSizes = extent.impliedSnapSizes().map(size => DraggableSheetExtent.sizeToPixels(size, extent.availablePixels, control.maxChildSize));
            ballistic.releaseVelocity = released;
            ballistic.position = position;
            ballistic.target = DraggableSheetExtent.snapTarget(position, released, pixelSnapSizes, DraggableSheetExtent.toleranceVelocity(control.Screen.devicePixelRatio));
            ballistic.velocity = DraggableSheetExtent.snapVelocity(position, ballistic.target, released, control.snapAnimationDuration);
            ballistic.lastPosition = position;
            const duration = DraggableSheetExtent.snapMilliseconds(position, ballistic.target, ballistic.velocity);
            if (duration === 0) {
                ballistic.tick(0);
                ballistic.completed();
                return;
            }
            ballistic.time = 0;
            snapRun.to = duration;
            snapRun.duration = duration;
            snapRun.restart();
        }

        // tick() (:978-1001)
        function tick(time: real) {
            const position = DraggableSheetExtent.snapPosition(ballistic.position, ballistic.target, ballistic.velocity, time / 1000);
            const delta = position - ballistic.lastPosition;
            ballistic.lastPosition = position;
            extent.addPixelDelta(delta);
            // the source hands the rest of the velocity on to the list here
            const atMax = control.maxChildSize <= extent.size;
            const atMin = control.minChildSize >= extent.size;
            if ((ballistic.releaseVelocity > 0 && atMax) || (ballistic.releaseVelocity < 0 && atMin))
                snapRun.stop();
        }

        // The size itself in the place of the sum of the steps (:992-998). A snap that ends
        // beside its snap size, in a room that changed under it, begins anew from where the
        // sheet is: the source's position is idle from here (:999), and the layout that
        // follows the last step asks it to settle (flutter: widgets/scroll_activity.dart:
        // 181-188). Not in a room without pixels, where a snap gets nowhere.
        function completed() {
            const snapSize = extent.currentSnapSize();
            if (!isNaN(snapSize))
                extent.updateSize(snapSize);
            else if (extent.availablePixels > 0)
                extent.goBallistic(0);
        }

        onTimeChanged: {
            if (snapRun.running)
                ballistic.tick(ballistic.time);
        }
    }

    // The time of the snap: the simulation says where the sheet is at it
    NumberAnimation {
        id: snapRun

        target: ballistic
        property: "time"
        from: 0
        onFinished: ballistic.completed()
    }

    // The animation of animateTo, whose value the sheet takes within its ends (:154-164)
    QtObject {
        id: animation

        property real value: 0

        onValueChanged: {
            if (sizeRun.running)
                extent.updateSize(animation.value);
        }
    }

    NumberAnimation {
        id: sizeRun

        target: animation
        property: "value"
        easing.type: Easing.BezierSpline
    }

    // FractionallySizedBox(heightFactor: currentSize, alignment: Alignment.bottomCenter)
    // (:716-720)
    Item {
        id: contentBox

        y: control.height - contentBox.height
        width: control.width
        height: extent.size * extent.roomHeight
        onHeightChanged: extent.applyNewDimensions()

        // The drag of the source's Scrollable, which is the child (VerticalDrag)
        VerticalDrag {
            id: sheetDrag

            mouse: false
            touchpad: true
            tracked: true
            onPressed: (x, y) => {
                sheetDrag.blocked = sheetDrag.inScrollable(contentBox, x, y);
                // position.hold() (flutter: widgets/scrollable.dart:863-866; :896-902)
                snapRun.stop();
                extent.held = true;
            }
            // _hold.cancel() (flutter: widgets/scrollable.dart:895-909,
            // widgets/scroll_activity.dart:238-241)
            onReleased: extent.holdCanceled()
            // position.drag(), which takes the hold's place (flutter:
            // widgets/scrollable.dart:869-880)
            onStarted: {
                extent.held = false;
                extent.dragging = true;
            }
            // ScrollDragController.update and applyUserOffset (flutter:
            // widgets/scroll_activity.dart:397-416; :905-914)
            onMoved: delta => {
                if (extent.dragging && delta !== 0 && DraggableSheetExtent.takesUserOffset(extent.size, control.minChildSize, control.maxChildSize, delta))
                    extent.addPixelDelta(-delta);
            }
            // ScrollDragController.end (flutter: widgets/scroll_activity.dart:419-441) with
            // the velocity of the vertical drag (flutter: gestures/monodrag.dart:875-899),
            // from the times of the events. Not Qt's estimate, which a finger that rests
            // before it lifts leaves at the velocity of its last move.
            onEnded: velocity => extent.dragEnded(-DraggableSheetExtent.flingVelocity(velocity, control.Theme.platform))
        }
    }
}
