// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the modal bottom sheet of its showModalBottomSheet
// (bottom_sheet.dart:1386-1448), with its ModalBottomSheetRoute (bottom_sheet.dart:938),
// _ModalBottomSheet (bottom_sheet.dart:679), BottomSheet (bottom_sheet.dart:286-459) and
// _DragHandle (bottom_sheet.dart:465), and the Material 3 defaults
// (generated/bottom_sheet_defaults_m3.g.dart); and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the modal route around it (widgets/routes.dart)
// and the vertical drag (gestures/monodrag.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A modal bottom sheet: what the source shows with showModalBottomSheet(), a surface that
// rises from the bottom edge of the window over a scrim.
//
//     BottomSheet {
//         id: sheet
//
//         showDragHandle: true
//         isScrollControlled: true
//
//         ColumnLayout {
//             width: sheet.availableWidth
//
//             ListTile { title: qsTr("Share"); onClicked: sheet.close() }
//         }
//     }
//
//     sheet.open()
//
// From Qt: open() shows the sheet and close() hides it, each with its animation; opened()
// and closed() say when. The content is the sheet's children, as in a Popup; the sheet
// gives it its width as availableWidth and its height as availableHeight.
//
// Properties, with the names and defaults of showModalBottomSheet:
// - showDragHandle: the drag handle at the top (default false, bottom_sheet.dart:1236).
// - enableDrag: the sheet can be dragged down and away (default true).
// - isDismissible: a tap on the scrim and Escape close the sheet (default true). Both are
//   the popup's closePolicy, which an app may set instead.
// - isScrollControlled and scrollControlDisabledMaxHeightRatio: the largest height, the
//   ratio 9/16 of the room without isScrollControlled, the whole room with it.
// - useSafeArea: the sheet keeps out of the window's safe-area insets at the top, the left
//   and the right, not at the bottom (bottom_sheet.dart:1244-1246; Qt's SafeArea of the
//   window's overlay).
// - barrierColor: the scrim, by default the color scheme's scrim at 32 %. The source's
//   ModalBottomSheetRoute alone defaults to black at 54 %; showModalBottomSheet passes
//   the Material 3 scrim (bottom_sheet.dart:1184, 1432-1437).
// - backgroundColor: the surface, by default surfaceContainerLow.
//
// Place and size. The room is the window, less the insets with useSafeArea. The sheet is
// as wide as the room, at most 640, in its middle (bottom_sheet_defaults_m3.g.dart:18,
// bottom_sheet.dart:442-448), and its bottom is the window's bottom edge
// (bottom_sheet.dart:653-655). It is as high as its content asks for, implicitHeight
// (with 48 above it for the drag handle), and no higher than the largest height
// (bottom_sheet.dart:643-651); the content gets what is left then. A Flickable as the
// content gives the height it wants as its implicitHeight (its contentHeight, say) and
// scrolls in what it gets. An app that sets width or height has a sheet of that size.
//
// The surface (background): backgroundColor, the upper corners 28 and the lower ones
// square, no shadow and no tint (bottom_sheet_defaults_m3.g.dart:13-17, 25-31: the
// elevation 1 has a transparent shadow color). The drag handle is a bar of 32 x 4 with
// round ends in onSurfaceVariant, in the middle of a box of 48 x 48 at the top
// (bottom_sheet.dart:495-512, bottom_sheet_defaults_m3.g.dart:37-40). The content's text
// style is bodyMedium (material.dart:472).
//
// Opening and closing (BottomSheetMotion): the sheet rises in 250 ms and sinks back in
// 200 ms along legacyDecelerate, which on the way down runs backwards in time
// (bottom_sheet.dart:29-31, 721-725). The scrim follows the same value along ease
// (bottom_sheet.dart:1264-1270).
//
// Dragging (bottom_sheet.dart:289-352, 764-823). With enableDrag the whole sheet can be
// dragged up and down; without it only the drag handle, when it is shown. The sheet
// follows the pointer from the moment the drag begins, which is after 1 px with a mouse or
// a touchpad and after 18 px with a finger or a pen (flutter 3.47.9: gestures/events.dart:
// 2552-2563, gestures/constants.dart:65, 103); the way up to there is not counted
// (gestures/monodrag.dart:801-812). It does not go higher than open, and the scrim fades
// with it. At the end of the drag the sheet closes when the pointer moved down faster than
// 700 px/s, or else when less than half of the sheet is above the bottom edge; otherwise
// it goes back up, in what is left of the 250 ms, along legacyDecelerate over the rest of
// the way. A sheet that closes after a drag sinks linearly, in what is left of the 200 ms.
//
// A drag that begins on a Flickable in the sheet that can scroll vertically is the
// Flickable's: it scrolls, and the sheet stays. In the source the list wins the gesture
// arena then, as a Scrollable takes vertical drags while it can scroll (flutter 3.47.9:
// widgets/scroll_physics.dart, shouldAcceptUserOffset). A drag on the drag handle, or on a
// part of the sheet that does not scroll (a list with nothing to scroll), moves the
// sheet. A list that an app keeps from scrolling with interactive: false counts as one that
// scrolls while it has more content than room, where the source's, with
// NeverScrollableScrollPhysics, leaves the drag to the sheet: Qt does not tell it from a list
// that something else than Qt scrolls. A drag that begins on a button or a tile moves the sheet and does not press it.
//
// While the sheet closes neither the scrim nor the sheet takes a pointer, as the source's
// route ignores pointers while it runs backwards (flutter 3.47.9: widgets/routes.dart:
// 2277-2281; DialogBarrier.qml, Dialog.qml), and it cannot be dragged
// (bottom_sheet.dart:294, 311-313).
//
// Keys and focus are those of the style's Dialog: the open sheet has the focus, Tab stays
// in it, and the focus goes back to where it was when it closes.
//
// For assistive technology the drag handle is a button named "Dismiss" whose press action
// closes the sheet (bottom_sheet.dart:487-494, material_localizations.dart:1239; English,
// for the app to translate, docs/decisions/0018); a pointer tap on it does nothing.
//
// For measuring and tests, read-only: background is the surface where it is at the moment,
// dragHandleItem the bar of the drag handle (null without one).
//
// Known deviations from the source:
// - The source's sheet is as wide as its content, at most 640; content that fills the
//   width, as a ListTile or a ListView does, makes it as wide as the room. Here the sheet
//   is as wide as the room, at most 640, whatever the content.
// - The velocity at the end of a drag is Qt's estimate of the pointer's velocity, not the
//   source's least-squares fit over the last 100 ms (flutter 3.47.9:
//   gestures/velocity_tracker.dart), and it counts whatever the distance of the last
//   moves (the source takes the velocity as 0 below 50 px/s or after less than the slop,
//   gestures/monodrag.dart:942-947).
// - material_ui closes the sheet through Navigator.maybePop(), so that a PopScope in the
//   sheet can refuse; the sheet then goes back up (bottom_sheet.dart:124-127, 809-823). The
//   Flutter SDK's sheet pops. Here the sheet closes: Qt has no route that could refuse.
// - The place follows the size of the window and of the sheet. A parent item that moves
//   while the sheet is open and still carries the sheet with it until the sheet's size or
//   motion changes: the sheet is placed as a popup of its parent.
// - A sheet that is opened again while it closes goes back up from where it is, along the
//   curve it has, and opened() comes after the 250 ms of every opening; the source pushes a
//   new route, whose sheet comes up from the bottom over the one that goes down.
// - Assistive technology reads the drag handle after the content; the source reads it
//   first. The route's name ("Dialog" on some platforms, bottom_sheet.dart:752-758) and the
//   scrim's name and hint (bottom_sheet.dart:1424-1425) are not added yet
//   (docs/decisions/0018).
// - While the sheet closes, what an app puts into it still takes presses, and the wheel
//   does not reach what lies below, as with the style's Dialog (Dialog.qml).
// - A press on the scrim of a sheet that is not dismissible does nothing; the source plays
//   the system's alert sound (flutter: widgets/modal_barrier.dart:225-234).
// - Not ported: the coupling with DraggableScrollableSheet (bottom_sheet.dart:354-360), the
//   AnimationStyle beyond the two durations (sheetAnimationStyle and its curves),
//   transitionAnimationController, the PopScope veto, the keyboard's insets (the source
//   has none either), constraints, clipBehavior, shape, elevation and shadowColor (the
//   shadow is transparent), dragHandleColor, dragHandleSize, the hover state of the drag
//   handle, onDragStart and onDragEnd, the route's semantics label, barrierLabel,
//   useRootNavigator, anchorPoint and the display features, the persistent bottom sheet
//   (showBottomSheet) and the BottomSheet widget alone.
T.Popup {
    id: control

    // bottom_sheet.dart:1405, 1236: null, then enableDrag && the theme's showDragHandle,
    // which is null
    property bool showDragHandle: false
    // bottom_sheet.dart:1404
    property bool enableDrag: true
    // bottom_sheet.dart:1403
    property bool isDismissible: true
    // bottom_sheet.dart:1400
    property bool isScrollControlled: false
    // bottom_sheet.dart:34, 1401
    property real scrollControlDisabledMaxHeightRatio: BottomSheetMotion.scrollControlDisabledMaxHeightRatio
    // bottom_sheet.dart:1406
    property bool useSafeArea: false
    // modalBarrierColor (bottom_sheet_defaults_m3.g.dart:34, bottom_sheet.dart:1432-1437)
    property color barrierColor: Qt.rgba(control.Theme.colorScheme.scrim.r, control.Theme.colorScheme.scrim.g, control.Theme.colorScheme.scrim.b, 0.32)
    // bottom_sheet_defaults_m3.g.dart:25, bottom_sheet.dart:1220-1224
    property color backgroundColor: control.Theme.colorScheme.surfaceContainerLow

    // The part, for measuring and tests
    readonly property Item dragHandleItem: control.showDragHandle ? handleBar : null

    // The place of the popup's parent in the overlay, from which x and y are counted
    function parentOrigin(): point {
        const overlay = layout.overlay;
        if (!overlay || !control.parent)
            return Qt.point(0, 0);
        return control.parent.mapToItem(overlay, 0, 0);
    }

    // The room of the sheet in the overlay (bottom_sheet.dart:1209-1246, 643-651)
    QtObject {
        id: layout

        readonly property Item overlay: control.T.Overlay.overlay
        // SafeArea(bottom: false) with useSafeArea (bottom_sheet.dart:1244-1246)
        readonly property real insetTop: control.useSafeArea && layout.overlay ? layout.overlay.SafeArea.margins.top : 0
        readonly property real insetLeft: control.useSafeArea && layout.overlay ? layout.overlay.SafeArea.margins.left : 0
        readonly property real insetRight: control.useSafeArea && layout.overlay ? layout.overlay.SafeArea.margins.right : 0
        readonly property real roomWidth: layout.overlay ? Math.max(0, layout.overlay.width - layout.insetLeft - layout.insetRight) : 0
        readonly property real roomHeight: layout.overlay ? Math.max(0, layout.overlay.height - layout.insetTop) : 0
        readonly property real maxHeight: control.isScrollControlled ? layout.roomHeight : layout.roomHeight * control.scrollControlDisabledMaxHeightRatio
    }

    // Where the motion is. progress is the value of the source's route animation, split
    // the Split that bends it (BottomSheetMotion).
    QtObject {
        id: motion

        property real progress: 0
        property real split: 0
        // from aboutToHide() until the sheet is hidden or shown again
        property bool closing: false

        readonly property real value: BottomSheetMotion.value(motion.progress, motion.split)

        // A new sheet (the source pushes a new route): the controller runs forward from 0,
        // where closed() has left it; one that was closing has not come there yet
        function begin() {
            run.from = motion.progress;
            run.to = 1;
            run.duration = BottomSheetMotion.forwardDuration(motion.progress);
            run.restart();
        }

        // controller.forward() from where the progress is, after a drag that does not
        // close (bottom_sheet.dart:344, 806, 775-797)
        function forward() {
            motion.split = motion.progress;
            run.stop();
            run.from = motion.progress;
            run.to = 1;
            run.duration = BottomSheetMotion.forwardDuration(motion.progress);
            run.restart();
        }
    }

    // The forward runs of the route's controller, which a drag stops
    // (flutter 3.47.9: animation/animation_controller.dart:381-386). Its own animation and
    // not the enter transition's, which cannot be stopped from outside.
    NumberAnimation {
        id: run

        target: motion
        property: "progress"
    }

    // The drag (bottom_sheet.dart:289-352). Two handlers with the slops of their devices;
    // whether a drag may begin is decided at the press.
    QtObject {
        id: drag

        // The press is on a part that does not move the sheet: a Flickable that scrolls,
        // or, without enableDrag, anything but the drag handle
        property bool blocked: false
        // The pointer's y in the scene at the last update. Not the handler's
        // activeTranslation, which counts from the press, where the source counts from the
        // moment the drag begins (flutter 3.47.9: gestures/monodrag.dart:801-812).
        property real lastY: 0

        // Whether the item at the point of the sheet's surface, or one of its parents in
        // the sheet, is a Flickable that can scroll vertically: one with more content than
        // room. Its interactive is not asked: a scroller other than Qt's own sets it to
        // false on the list that it scrolls.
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

        function inHandle(x: real, y: real): bool {
            return control.showDragHandle && x >= handleBox.x && x < handleBox.x + handleBox.width && y >= handleBox.y && y < handleBox.y + handleBox.height;
        }

        // A press on the surface at (x, y)
        function pressed(x: real, y: real) {
            if (motion.closing) {
                drag.blocked = true;
                return;
            }
            if (!control.enableDrag) {
                drag.blocked = !drag.inHandle(x, y);
                return;
            }
            const content = control.contentItem;
            const inContent = content.mapFromItem(control.background, x, y);
            drag.blocked = drag.inScrollable(content, inContent.x, inContent.y);
        }

        function started(sceneY: real) {
            drag.lastY = sceneY;
            // the route animation itself (bottom_sheet.dart:764-773)
            motion.split = 1;
        }

        // value -= primaryDelta / height (bottom_sheet.dart:305-315)
        function moved(sceneY: real) {
            const delta = sceneY - drag.lastY;
            drag.lastY = sceneY;
            if (motion.closing || delta === 0 || control.height <= 0)
                return;
            run.stop();
            motion.progress = Math.max(0, Math.min(1, motion.progress - delta / control.height));
        }

        // bottom_sheet.dart:317-352, 799-823
        function ended(velocity: real) {
            if (motion.closing)
                return;
            if (BottomSheetMotion.closesOnRelease(motion.progress, velocity))
                control.close();
            else
                motion.forward();
        }
    }

    QtObject {
        id: noPointer

        function contains(point: point): bool {
            return false;
        }
    }

    x: layout.insetLeft + (layout.roomWidth - control.width) / 2 - control.parentOrigin().x
    y: (layout.overlay ? layout.overlay.height : 0) - control.height * motion.value - control.parentOrigin().y
    implicitWidth: Math.min(BottomSheetMotion.maxWidth, layout.roomWidth)
    implicitHeight: Math.min(layout.maxHeight, control.implicitContentHeight + control.topPadding + control.bottomPadding)

    // What the sheet's children inherit: the Material's text style, bodyMedium
    // (material.dart:472)
    font: control.Theme.textTheme.bodyMedium.font

    popupType: T.Popup.Item // docs/decisions/0010
    modal: true
    focus: true
    closePolicy: control.isDismissible ? T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside : T.Popup.NoAutoClose
    padding: 0
    // kMinInteractiveDimension above the content with the drag handle
    // (bottom_sheet.dart:433-435)
    topPadding: control.showDragHandle ? Theme.minInteractiveDimension : 0

    // The popup's own item takes no pointer while the sheet closes (see above)
    Binding {
        target: control.background ? control.background.parent : null
        property: "containmentMask"
        value: noPointer
        when: motion.closing
        restoreMode: Binding.RestoreBindingOrValue
    }

    onAboutToShow: motion.closing = false
    onAboutToHide: motion.closing = true
    onOpened: motion.closing = false
    onClosed: {
        motion.closing = false;
        run.stop();
        motion.progress = 0;
        motion.split = 0;
    }

    // The route's controller forward from 0 in 250 ms (bottom_sheet.dart:29, 1164-1168)
    enter: Transition {
        SequentialAnimation {
            ScriptAction {
                script: motion.begin()
            }
            PauseAnimation {
                duration: BottomSheetMotion.enterDuration
            }
        }
    }

    // The controller back from where it is, in the share of 200 ms that is left
    // (bottom_sheet.dart:30, 1170-1175; flutter 3.47.9: widgets/routes.dart:377-391,
    // animation/animation_controller.dart:652-666)
    exit: Transition {
        SequentialAnimation {
            ScriptAction {
                script: run.stop()
            }
            NumberAnimation {
                target: motion
                property: "progress"
                to: 0
                duration: BottomSheetMotion.reverseDuration(motion.progress)
            }
        }
    }

    // The Material (bottom_sheet.dart:417-424): the color, the shape, no shadow
    background: Rectangle {
        // bottom_sheet_defaults_m3.g.dart:15-17
        topLeftRadius: 28
        topRightRadius: 28
        bottomLeftRadius: 0
        bottomRightRadius: 0
        color: control.backgroundColor

        // The drag handle's box: kMinInteractiveDimension square (bottom_sheet.dart:495-498),
        // at the top in the middle (Alignment.topCenter, bottom_sheet.dart:430)
        Item {
            id: handleBox

            x: (parent.width - width) / 2
            y: 0
            width: Math.max(handleBar.width, Theme.minInteractiveDimension)
            height: Math.max(handleBar.height, Theme.minInteractiveDimension)
            visible: control.showDragHandle

            Accessible.role: Accessible.Button
            Accessible.name: qsTr("Dismiss") // material_localizations.dart:1239
            Accessible.onPressAction: control.close()

            Rectangle {
                id: handleBar

                x: (parent.width - width) / 2
                y: (parent.height - height) / 2
                // dragHandleSize (bottom_sheet_defaults_m3.g.dart:40)
                width: 32
                height: 4
                radius: height / 2 // bottom_sheet.dart:503
                // dragHandleColor (bottom_sheet_defaults_m3.g.dart:37), at full opacity
                color: control.Theme.colorScheme.onSurfaceVariant
            }
        }

        // A mouse or a touchpad: hit slop 1 (flutter 3.47.9: gestures/constants.dart:103)
        DragHandler {
            id: preciseDrag

            target: null
            enabled: !motion.closing
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            dragThreshold: 1
            xAxis.enabled: false
            yAxis.enabled: !drag.blocked
            onGrabChanged: (transition, point) => {
                if (transition === PointerDevice.GrabPassive)
                    drag.pressed(point.position.x, point.position.y);
            }
            onActiveChanged: {
                if (preciseDrag.active)
                    drag.started(preciseDrag.centroid.scenePosition.y);
                else
                    drag.ended(preciseDrag.centroid.velocity.y);
            }
            onCentroidChanged: {
                if (preciseDrag.active)
                    drag.moved(preciseDrag.centroid.scenePosition.y);
            }
        }

        // A finger or a pen: hit slop kTouchSlop, 18 (flutter 3.47.9:
        // gestures/constants.dart:65, gestures/events.dart:2552-2563)
        DragHandler {
            id: touchDrag

            target: null
            enabled: !motion.closing
            acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
            dragThreshold: 18
            xAxis.enabled: false
            yAxis.enabled: !drag.blocked
            onGrabChanged: (transition, point) => {
                if (transition === PointerDevice.GrabPassive)
                    drag.pressed(point.position.x, point.position.y);
            }
            onActiveChanged: {
                if (touchDrag.active)
                    drag.started(touchDrag.centroid.scenePosition.y);
                else
                    drag.ended(touchDrag.centroid.velocity.y);
            }
            onCentroidChanged: {
                if (touchDrag.active)
                    drag.moved(touchDrag.centroid.scenePosition.y);
            }
        }
    }

    T.Overlay.modal: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: BottomSheetMotion.barrierShare(motion.progress)
    }

    T.Overlay.modeless: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: BottomSheetMotion.barrierShare(motion.progress)
    }
}
