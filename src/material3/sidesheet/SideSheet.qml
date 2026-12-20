// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Android views, material-components-android 1.14.0
// (https://github.com/material-components/material-components-android): its side sheets
// (lib/java/com/google/android/material/sidesheet/: SideSheetBehavior.java,
// SideSheetDialog.java, SheetDialog.java, RightSheetDelegate.java, SheetUtils.java,
// res/values/tokens.xml, res/values/dimens.xml, res/values/styles.xml,
// res/values/themes_base.xml (the dialog theme of the scrim), and the window
// animations res/anim/m3_side_sheet_enter_from_right.xml, m3_side_sheet_exit_to_right.xml,
// m3_side_sheet_enter_from_left.xml, m3_side_sheet_exit_to_left.xml), with the scrim of its
// dialog theme (dialog/res/values/tokens.xml, dialog/res/values/themes_overlay.xml) and the
// easing of its motion tokens (motion/res/values/tokens.xml).
// Copyright (C) 2022 The Android Open Source Project. Copyright (C) 2023 The Android Open
// Source Project.
// From AndroidX customview 1.2.0, the drag helper of the behavior
// (androidx/customview/widget/ViewDragHelper.java). Copyright 2018 The Android Open Source
// Project.
// From the Android framework (https://android.googlesource.com/platform/frameworks/base) at
// 1cdfff555f4a, the fling velocities and the touch slop that the drag helper reads
// (core/java/android/view/ViewConfiguration.java). Copyright (C) 2006 The Android Open Source
// Project.
// All used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md.
// From the Flutter framework 3.47.9 (https://github.com/flutter/flutter): the slops of the
// drag (gestures/constants.dart), as the style's bottom sheet has them. Copyright 2014 The
// Flutter Authors. Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// From the Material 3 specification (m3.material.io/components/side-sheets/specs,
// "Standard side sheet measurements" and "Modal side sheet measurements", and
// m3.material.io/components/side-sheets/accessibility, read 2026-12-19): the layout inside
// the sheet, which the library leaves to the app, and the role and keys for assistive
// technology; its numbers are cited as facts. The Qt integration and all changes are part of
// this project (BSD-3-Clause, see LICENSE).
//
// Short references (docs/decisions/0025): SS is mdc-android:
// lib/java/com/google/android/material/sidesheet, VDH androidx customview 1.2.0:
// androidx/customview/widget/ViewDragHelper.java, SITE the specification's pages above. The
// numbers themselves, with their lines, are in sidesheetmotion.h.

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A side sheet: a surface at a side edge with content that belongs to the page beside it. A
// component that Flutter's Material library does not have; it is ported from
// material-components-android, where SideSheetBehavior moves a sheet of the page and
// SideSheetDialog shows one over a scrim (docs/decisions/0025).
//
//     SideSheet {
//         id: filters
//
//         headline: qsTr("Filters")
//         actions: [
//             FilledButton { text: qsTr("Apply"); onClicked: filters.close() }
//         ]
//
//         Column {
//             width: filters.availableWidth
//
//             CheckboxListTile { width: parent.width; title: qsTr("Downloaded") }
//         }
//     }
//
//     filters.open()
//
// From Qt: open() shows the sheet and close() hides it, each with its motion; opened() and
// closed() say when it has come there. closePolicy is the modal sheet's, as a Popup's. The
// content is the sheet's children; the sheet gives it its width as availableWidth and its
// height as availableHeight.
//
// Variants and modes, with the library's names:
// - modal false, the default: the standard sheet (SideSheetBehavior). An item of the page,
//   at the side edge of its parent, as high as the parent, over what else is in it. A
//   standard sheet starts hidden (SS/SideSheetBehavior.java:112-114). Its color is surface
//   and it has no elevation (SS/res/values/tokens.xml:25, 27). Its surface takes every press,
//   the wheel and the hover of a mouse that what is on it does not, so that nothing under the
//   sheet reacts to them, as BottomAppBar does for itself.
// - coplanar: a standard sheet beside which the body shrinks: the library sets the margin of
//   a sibling, the coplanar sibling, at the sheet's side to the parent's width less the
//   sheet's left, frame by frame, once the sheet is on screen
//   (SS/RightSheetDelegate.java:95-104). Here the sheet gives that margin as coplanarMargin,
//   and the body binds its margin at the sheet's side to it (rightEdge says which side):
//
//       Item {
//           anchors.fill: parent
//           anchors.rightMargin: sheet.coplanarMargin
//       }
//
//   It is 0 for a sheet that is not coplanar. The site's "standard side sheet, the body
//   shrinks" is this mode (m3.material.io/components/side-sheets/guidelines, "Adaptive
//   design", read 2026-12-19).
// - modal true: the modal sheet (SideSheetDialog): a popup over the window at its side edge,
//   as high as the window, over a scrim of the color scheme's scrim at 32 % (barrierColor;
//   SideSheetMotion.scrimOpacity), in surfaceContainerLow at the elevation 1
//   (SS/res/values/tokens.xml:24, 26), with its corners 16 on the inner side
//   (tokens.xml:31-33). A tap outside closes it and Escape does (SS/SheetDialog.java:66-67);
//   closePolicy can keep them from it. It has the focus while it is open, Tab stays in it,
//   and the focus goes back to where it was when it closes, as with the style's Dialog.
// - detached: the sheet keeps 16 from every side of its room, and all its corners are 16
//   (SS/res/values/dimens.xml:19, styles.xml:37, 55; tokens.xml:29).
// - sheetEdge: SideSheet.EndEdge, the default (SS/res/values/styles.xml:27), StartEdge,
//   LeftEdge or RightEdge (Left and Right are taken by Item's TransformOrigin). EndEdge is
//   the right edge, and in a mirrored layout (LayoutMirroring) the left one, where
//   everything is mirrored: the corners, the drag, the header and the actions.
//   rightEdge says which edge it is.
// - draggable: the sheet can be dragged toward its edge and away (default true,
//   SS/SideSheetBehavior.java:110).
// - sheetState: SideSheet.Hidden, Expanded, Dragging or Settling, the behavior's states;
//   progress, the share of the sheet's way from hidden (0) to expanded (1) at the moment. A
//   modal sheet is Settling while it slides in and out, as a standard one while it slides.
//
// The kind may change while the sheet is shown, as an app changes it by the window's width
// (modal: window.width < 840, say): the sheet stays where it is in the other kind, without a
// slide, its popup and scrim come or go at once, and opened() and closed() are not emitted
// for it. A slide or a drag goes on in the new kind; a modal sheet that was on its way out
// slides out as a standard one.
//
// Size: 256 wide (SideSheetMotion.sheetWidth; an app may set width), at most 400 (the site's
// largest width, SITE).
//
// Motion. The modal sheet slides in and out in 275 ms along the emphasized curve
// (SS/res/anim/m3_side_sheet_enter_from_right.xml, m3_side_sheet_exit_to_right.xml; the curve
// is the framework's Curves.easeInOutCubicEmphasized, which is the same path, motion/curves.h).
// The library translates the window from 100 % of its width; here the sheet slides its whole
// way, its width and its margin at the edge, so that a detached sheet is out of sight at the
// start too. The standard sheet slides as the drag helper slides a view without a velocity:
// the time grows with the distance, (distance / way + 1) x 256 ms, at most 600 ms, along a
// quintic ease-out (VDH:341-346, 591-603, 748-768; SS/SideSheetBehavior.java:765-772). The
// scrim follows the progress: neither origin says how it fades (Android's window manager
// dims the window), so it shows the progress's share of its color, as the bottom sheet's
// scrim follows its route (BottomSheet.qml).
//
// Dragging (SS/SideSheetBehavior.java:837-885; RightSheetDelegate.java:62-79, 127-140). The
// drag begins across the sheet after the style's slops, more than 1 px with a mouse and 18 px
// with a finger, where the library's drag helper takes Android's touch slop of 8 dp for every
// pointer (VDH:1426-1442; see the drag handlers below), and from then on the
// sheet follows the pointer, between expanded and hidden, without overshoot. The release
// velocity is the drag helper's, that of Android's VelocityTracker from the events' times
// (ReleaseVelocity, gesture/pointervelocity.h, as the swipeable list item's): none when the
// tracker did not follow the press that is lifted or the pointer stood still more than 40 ms
// before the lift, 0 below 50 px/s and at most 8000 px/s
// (VDH:1556-1564; ViewConfiguration.java:240, 245). The sheet then goes on to expanded when it
// moves away from its edge; to hidden when it moves toward the edge faster than 500 / 3, about
// 167 px/s, and more across than along (SS/RightSheetDelegate.java:70-73: the library's 500 is
// device pixels a second, taken at the density 3.0 as the swipeable list item's,
// docs/decisions/0025) or when it is past the middle of its way; otherwise back to expanded.
// It slides there along the same quintic curve in the drag helper's time after a release:
// about 4000 x half the parent's width / the velocity, a little more for a longer way, at most
// 600 ms, shortened by a vertical velocity; or as above when the release is slower than 50 px/s
// (SideSheetMotion::settleDuration; VDH:649-658, 727-768, 804-808). The velocities are those
// across and along, as the tracker has both whatever axis the handler drags. A modal sheet
// that is dragged away closes. While a modal sheet opens or closes it cannot be dragged.
// open() and close() during a drag win over it: the rest of the drag is not followed.
//
// The layout inside the sheet, which the library leaves to the app, is the site's (SITE):
// - headline: a header at the top with the headline in titleLarge and onSurfaceVariant, the
//   close button at its end, 24 from the sheet's start and end and 12 between them; with
//   showBackButton a back button before the headline, 16 from the start. The close button
//   closes the sheet; the back button emits backClicked(). The site requires a close
//   affordance in every side sheet: a sheet without a headline has no header, and the app
//   gives the close affordance itself.
// - actions: buttons at the bottom, in a bar 72 high, 16 below its top, from 24 at the start,
//   8 apart (the site gives no space between them: the nearest part of the pinned source,
//   the actions of a dialog, dialog.dart:887).
// - the content: between them, inside 24 at the start and the end.
// The site gives no place above or below the header's elements, nor the exact places of the
// headline and the close button, only the paddings: the header begins at the sheet's top, and
// its height is its tallest element.
// Its "24 below" the actions does not fit: 16 above, a button 40 high and 24 below are 80, not
// the bar's 72. The bar keeps its 72 and the 16 above the buttons, and the 24 is not used.
//
// A modal sheet keeps its content out of the window's safe area at the top, the bottom and
// its edge (SafeArea of the overlay), less its own margin when detached; the surface goes to
// the window's edges. A standard sheet lies where the page puts it.
//
// For assistive technology the sheet has the role Dialog and the headline as its name
// (SITE, accessibility). The close and the back button are the style's CloseButton ("Close")
// and BackButton ("Back"); Tab reaches them, Space presses them.
//
// For measuring and tests, read-only: background is the surface where it is at the moment,
// headlineItem the headline's line, backButtonItem and closeButtonItem the buttons,
// actionsItem the row of the actions (each null without it), contentItem the box of the
// content, popup the modal sheet's popup (also there, closed, for a standard sheet).
//
// Why one item and a popup inside it: the standard sheet belongs into its page, below the
// page's popups and clipped by what clips the page, which a popup is not; the modal sheet
// has to be above the whole window with the focus and the scrim of a popup, as the bottom
// sheet is (BottomSheet.qml: popupType Popup.Item, DialogBarrier, no pointer while it
// closes). The sheet's surface lies in the item, or in the popup while modal.
//
// Known deviations from the origins and what is not ported:
// - The place is not rounded to whole pixels, as the library's views are; a slide runs on Qt
//   Quick's clock.
// - A press on a sliding sheet stops it only when it becomes a drag; the drag helper catches
//   the sheet at the press.
// - A modal sheet that is opened again while it closes slides back from where it is in the
//   whole 275 ms; Android starts its window animation anew.
// - Not ported: the SideSheetCallback (onSlide, onStateChanged) beyond sheetState and
//   progress, the behavior's hideFriction and the expanded offset as properties,
//   setSheetEdge's gravity values beyond the four here, predictive back (Android only),
//   the dialog's own theme overlays, the divider of the site's anatomy (the site gives no
//   place for it; a Divider or VerticalDivider of the app's), keyboard handling inside the
//   sheet.
Item {
    id: control

    // The edges, setSheetEdge's gravities (SS/res/values/styles.xml:27: end by default)
    enum SheetEdge {
        EndEdge,
        StartEdge,
        LeftEdge,
        RightEdge
    }

    // The behavior's states (SS/SideSheetBehavior.java)
    enum SheetState {
        Hidden,
        Expanded,
        Dragging,
        Settling
    }

    property bool modal: false
    property bool coplanar: false
    property bool detached: false
    property int sheetEdge: SideSheet.EndEdge
    property bool draggable: true // SS/SideSheetBehavior.java:110
    // SS/res/values/tokens.xml:24-25
    property color backgroundColor: control.modal ? control.Theme.colorScheme.surfaceContainerLow : control.Theme.colorScheme.surface
    // SS/res/values/tokens.xml:26-27
    property real elevation: control.modal ? SideSheetMotion.modalElevation : SideSheetMotion.standardElevation
    property color barrierColor: Qt.rgba(control.Theme.colorScheme.scrim.r, control.Theme.colorScheme.scrim.g, control.Theme.colorScheme.scrim.b, SideSheetMotion.scrimOpacity)
    // SS/SheetDialog.java:66-67: cancelable and canceledOnTouchOutside
    property int closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside

    property string headline: ""
    property bool showBackButton: false
    property list<Item> actions
    default property alias contentData: contentBox.data

    readonly property int sheetState: motion.state
    readonly property real progress: motion.progress
    readonly property bool rightEdge: layout.rightEdge
    readonly property real coplanarMargin: control.coplanar && !control.modal ? motion.progress * layout.range : 0
    readonly property real availableWidth: contentBox.width
    readonly property real availableHeight: contentBox.height

    // The parts, for measuring and tests
    readonly property Item background: surfaceBox
    readonly property Item headlineItem: header.shown ? headlineLabel : null
    readonly property Item backButtonItem: header.shown && control.showBackButton ? backButton : null
    readonly property Item closeButtonItem: header.shown ? closeButton : null
    readonly property Item actionsItem: control.actions.length > 0 ? actionsRow : null
    readonly property Item contentItem: contentBox
    readonly property T.Popup popup: dialog

    signal opened
    signal closed
    signal backClicked

    function open(): void {
        if (control.modal) {
            dialog.open();
            return;
        }
        // a drag that goes on gives way to the call
        if (motion.state === SideSheet.Dragging)
            motion.dragIgnored = true;
        if (!motion.ready) {
            motion.jump(1);
            return;
        }
        motion.slideTo(1, SideSheetMotion.slideDuration((1 - motion.progress) * layout.range, layout.range), SideSheetMotion.SlideCurve);
    }

    function close(): void {
        // a drag that goes on gives way to the call
        if (motion.state === SideSheet.Dragging)
            motion.dragIgnored = true;
        if (control.modal) {
            dialog.close();
            return;
        }
        if (!motion.ready) {
            motion.jump(0);
            return;
        }
        motion.slideTo(0, SideSheetMotion.slideDuration(motion.progress * layout.range, layout.range), SideSheetMotion.SlideCurve);
    }

    // Takes the actions into the row, in their order. One that is in its place stays there
    // (see AppBar.qml: Qt's Row does not show an item that was taken out and put in again).
    function adoptActions(): void {
        // one that was taken out of actions leaves the row
        for (let i = actionsRow.children.length - 1; i >= 0; --i) {
            const old = actionsRow.children[i];
            if (control.actions.indexOf(old) < 0)
                old.parent = null;
        }
        for (let i = 0; i < control.actions.length; ++i) {
            const item = control.actions[i] as Item;
            if (item.parent === actionsRow)
                continue;
            // behind the others (AppBar.qml)
            item.parent = null;
            item.parent = actionsRow;
        }
    }

    // The kind changes (modal): an open sheet stays open in the other kind, where it is,
    // without a slide and without opened() or closed(); a slide or a drag goes on in it. The
    // popup opens or closes at once for it (motion.switching).
    function switchKind(): void {
        if (!motion.complete)
            return;
        if (control.modal) {
            if (motion.progress === 0 && motion.state === SideSheet.Hidden)
                return;
            motion.switching = true;
            dialog.open();
            return;
        }
        if (!dialog.visible)
            return;
        const wasClosing = motion.closing;
        motion.closing = false;
        motion.switching = true;
        dialog.close();
        // a modal sheet that was on its way out goes on as a standard one
        if (wasClosing)
            control.close();
    }

    // The room of the sheet and its place in it
    QtObject {
        id: layout

        readonly property Item overlay: control.T.Overlay.overlay
        readonly property Item room: control.modal ? layout.overlay : control.parent
        readonly property real roomWidth: layout.room ? layout.room.width : 0
        readonly property real roomHeight: layout.room ? layout.room.height : 0
        readonly property bool mirrored: control.LayoutMirroring.enabled
        readonly property bool rightEdge: control.sheetEdge === SideSheet.RightEdge || (control.sheetEdge === SideSheet.EndEdge && !layout.mirrored) || (control.sheetEdge === SideSheet.StartEdge && layout.mirrored)
        // SS/res/values/dimens.xml:19, on every side of a detached sheet
        readonly property real margin: control.detached ? SideSheetMotion.detachedMargin : 0
        readonly property real sheetWidth: Math.min(control.width, SideSheetMotion.maxWidth)
        readonly property real sheetHeight: Math.max(0, layout.roomHeight - 2 * layout.margin)
        // The way between hidden and expanded: the sheet's width and its margin at the edge
        // (SS/SideSheetBehavior.java:765-772, 845-848). Hidden, the sheet lies just beyond the
        // room's edge (RightSheetDelegate.java:127-135).
        readonly property real range: layout.sheetWidth + layout.margin
        readonly property real sheetLeft: layout.rightEdge ? layout.roomWidth - motion.progress * layout.range : -layout.sheetWidth + motion.progress * layout.range
        // The distance of the inner side from the room's far side: the sheet's right for a
        // right sheet (RightSheetDelegate.java:76-79), mirrored for a left one
        readonly property real edgeDistance: layout.rightEdge ? layout.sheetLeft + layout.sheetWidth : layout.roomWidth - layout.sheetLeft

        // The window's safe area that the modal sheet's content keeps out of, less its margin
        readonly property real insetTop: control.modal && layout.overlay ? Math.max(0, layout.overlay.SafeArea.margins.top - layout.margin) : 0
        readonly property real insetBottom: control.modal && layout.overlay ? Math.max(0, layout.overlay.SafeArea.margins.bottom - layout.margin) : 0
        readonly property real insetLeft: control.modal && layout.overlay && !layout.rightEdge ? Math.max(0, layout.overlay.SafeArea.margins.left - layout.margin) : 0
        readonly property real insetRight: control.modal && layout.overlay && layout.rightEdge ? Math.max(0, layout.overlay.SafeArea.margins.right - layout.margin) : 0

        // The modal sheet is drawn at its place by a translation of the popup's item, which
        // Qt keeps in the middle of the window (anchors.centerIn), as the style's Dialog is
        // moved: a popup counts its x and y from its parent, and mapToItem() does not tell
        // when the parent moves
        readonly property Translate shift: Translate {
            x: layout.sheetLeft - (layout.roomWidth - layout.sheetWidth) / 2
            y: layout.margin - (layout.roomHeight - layout.sheetHeight) / 2
        }
    }

    // What moves: the progress, by a slide or a drag
    QtObject {
        id: motion

        property real progress: 0
        property int state: SideSheet.Hidden
        // the last stable state of the standard sheet
        property int stable: SideSheet.Hidden
        // A slide: from, to, its curve (SideSheetMotion.Curve) and the share of its time
        property real from: 0
        property real to: 0
        property int curve: SideSheetMotion.SlideCurve
        property real time: 0
        // the component is complete and its first events are done: open() and close()
        // before that put the sheet where it goes at once
        property bool ready: false
        // the component is complete: a change of the kind before that changes nothing
        property bool complete: false
        // from aboutToHide() of the modal sheet until it is hidden or shown again
        property bool closing: false
        // the modal sheet closes where it is, after a drag took it away
        property bool closeAtOnce: false
        // the popup opens or closes for a change of the kind (switchKind())
        property bool switching: false
        // open() or close() came during a drag: the rest of the drag is not followed
        property bool dragIgnored: false
        // The pointer's x in the scene at the last move of a drag: the way counts from the
        // moment the drag begins
        property real lastX: 0

        function jump(target: real): void {
            run.stop();
            motion.progress = target;
            motion.rest();
        }

        function slideTo(target: real, duration: int, curve: int): void {
            run.stop();
            if (duration <= 0 || motion.progress === target) {
                motion.jump(target);
                return;
            }
            motion.from = motion.progress;
            motion.to = target;
            motion.curve = curve;
            motion.time = 0;
            motion.state = SideSheet.Settling;
            run.duration = duration;
            run.restart();
        }

        // opened() and closed() when the sheet comes to another stable state, of either kind
        function reach(state: int): void {
            if (state === motion.stable)
                return;
            motion.stable = state;
            if (state === SideSheet.Expanded)
                control.opened();
            else
                control.closed();
        }

        // The sheet came to rest at 0 or 1
        function rest(): void {
            if (control.modal) {
                if (motion.closing)
                    return;
                if (motion.progress === 0 && motion.state !== SideSheet.Hidden && dialog.visible) {
                    // dragged away (SS/SheetDialog.java: hidden cancels the dialog)
                    motion.closeAtOnce = true;
                    dialog.close();
                } else if (motion.progress >= 1) {
                    motion.state = SideSheet.Expanded;
                    motion.reach(SideSheet.Expanded);
                }
                return;
            }
            const state = motion.progress >= 1 ? SideSheet.Expanded : SideSheet.Hidden;
            motion.state = state;
            motion.reach(state);
        }

        function dragStarted(sceneX: real): void {
            motion.dragIgnored = false;
            run.stop();
            motion.lastX = sceneX;
            motion.state = SideSheet.Dragging;
        }

        // clampViewPositionHorizontal (SS/SideSheetBehavior.java:837-843,
        // RightSheetDelegate.java:127-135): between expanded and hidden
        function dragMoved(sceneX: real): void {
            const delta = sceneX - motion.lastX;
            motion.lastX = sceneX;
            if (motion.dragIgnored || delta === 0 || !(layout.range > 0))
                return;
            const towardEdge = layout.rightEdge ? delta : -delta;
            motion.progress = Math.max(0, Math.min(1, motion.progress - towardEdge / layout.range));
        }

        // onViewReleased (SS/SideSheetBehavior.java:855-885), with the velocities as the drag
        // helper hands them on (VDH:1556-1564); settleCapturedViewAt takes them raw and clamps
        // them itself (VDH:655-657, 728-729)
        function dragEnded(velocityX: real, velocityY: real): void {
            if (motion.dragIgnored)
                return;
            const vx = SideSheetMotion.clampVelocity(velocityX);
            const vy = SideSheetMotion.clampVelocity(velocityY);
            const target = SideSheetMotion.expandsOnRelease(motion.progress, layout.rightEdge ? vx : -vx, vy, layout.edgeDistance) ? 1 : 0;
            const distance = Math.abs(target - motion.progress) * layout.range;
            motion.state = SideSheet.Settling;
            motion.slideTo(target, SideSheetMotion.settleDuration(distance, layout.range, layout.roomWidth, velocityX, velocityY), SideSheetMotion.SlideCurve);
        }

        onTimeChanged: {
            if (run.running)
                motion.progress = motion.from + (motion.to - motion.from) * SideSheetMotion.curveValue(motion.curve, motion.time);
        }
    }

    // The slide: its time, linear; the curve is applied to it (SideSheetMotion.curveValue)
    NumberAnimation {
        id: run

        target: motion
        property: "time"
        from: 0
        to: 1
        onFinished: {
            motion.progress = motion.to;
            motion.rest();
        }
    }

    NoPointer {
        id: noPointer
    }

    // The standard sheet is this item, at its place in the parent; the modal one is the popup
    x: control.modal ? 0 : layout.sheetLeft
    y: control.modal ? 0 : layout.margin
    implicitWidth: SideSheetMotion.sheetWidth
    height: control.modal ? 0 : layout.sheetHeight

    onActionsChanged: control.adoptActions()
    onModalChanged: control.switchKind()
    Component.onCompleted: {
        motion.complete = true;
        control.adoptActions();
        Qt.callLater(() => {
            motion.ready = true;
        });
    }

    // The modal sheet: a dialog of Qt's templates, which gives it the role Dialog and the
    // headline as its name (docs/decisions/0010 for the popup type)
    T.Dialog {
        id: dialog

        anchors.centerIn: layout.overlay
        width: layout.sheetWidth
        height: layout.sheetHeight
        popupType: T.Popup.Item
        modal: true
        focus: true
        closePolicy: control.closePolicy
        padding: 0
        background: null
        title: control.headline

        // The popup's Theme, made with the sheet, before its content's: the content and the
        // actions are made outside the popup and moved into it, and only find a popup's Theme
        // that exists (theme.cpp, ensurePopupTheme()); Dialog, BottomSheet and Menu read
        // their own from their creation on
        readonly property bool themeDark: dialog.Theme.dark

        Binding {
            target: dialog.contentItem ? dialog.contentItem.parent : null
            property: "transform"
            value: layout.shift
        }

        // The popup's own item takes no pointer while the sheet closes, as the bottom
        // sheet's (BottomSheet.qml)
        Binding {
            target: dialog.contentItem ? dialog.contentItem.parent : null
            property: "containmentMask"
            value: noPointer
            when: motion.closing
            restoreMode: Binding.RestoreBindingOrValue
        }

        onAboutToShow: {
            motion.closing = false;
            motion.closeAtOnce = false;
            if (!motion.switching)
                motion.state = SideSheet.Settling;
        }
        onAboutToHide: {
            if (!motion.switching)
                motion.closing = true;
        }
        onOpened: {
            motion.closing = false;
            if (motion.switching) {
                motion.switching = false;
                return;
            }
            if (motion.progress >= 1)
                motion.reach(SideSheet.Expanded);
        }
        onClosed: {
            if (motion.switching) {
                motion.switching = false;
                return;
            }
            motion.closing = false;
            motion.closeAtOnce = false;
            run.stop();
            motion.progress = 0;
            motion.state = SideSheet.Hidden;
            motion.reach(SideSheet.Hidden);
        }

        // The window animations: the whole way in 275 ms along the emphasized curve
        // (SS/res/anim/m3_side_sheet_enter_from_right.xml:18-23)
        enter: Transition {
            SequentialAnimation {
                ScriptAction {
                    script: {
                        if (!motion.switching)
                            motion.slideTo(1, SideSheetMotion.modalDuration, SideSheetMotion.EmphasizedCurve);
                    }
                }
                PauseAnimation {
                    duration: motion.switching ? 0 : SideSheetMotion.modalDuration
                }
            }
        }

        // SS/res/anim/m3_side_sheet_exit_to_right.xml:18-23; a sheet that was dragged away
        // is already there
        exit: Transition {
            SequentialAnimation {
                ScriptAction {
                    script: {
                        if (!motion.switching)
                            motion.slideTo(0, motion.closeAtOnce ? 0 : SideSheetMotion.modalDuration, SideSheetMotion.EmphasizedCurve);
                    }
                }
                PauseAnimation {
                    duration: motion.switching || motion.closeAtOnce ? 0 : SideSheetMotion.modalDuration
                }
            }
        }

        T.Overlay.modal: DialogBarrier {
            dialog: dialog
            barrierColor: control.barrierColor
            driven: true
            share: motion.progress
        }

        T.Overlay.modeless: DialogBarrier {
            dialog: dialog
            barrierColor: control.barrierColor
            driven: true
            share: motion.progress
        }
    }

    // The sheet itself: in this item, or in the popup while modal
    Item {
        id: surface

        parent: control.modal ? dialog.contentItem : control
        x: 0
        y: 0
        width: layout.sheetWidth
        height: control.modal ? (parent ? parent.height : 0) : layout.sheetHeight
        // A hidden standard sheet is not drawn and not in the tab chain
        visible: control.modal || motion.progress > 0 || motion.state !== SideSheet.Hidden
        LayoutMirroring.enabled: layout.mirrored
        LayoutMirroring.childrenInherit: true

        // SITE, accessibility; the modal sheet's popup has the role itself
        Accessible.role: Accessible.Dialog
        Accessible.name: control.headline
        Accessible.ignored: control.modal

        // The surface takes every press, the wheel and the hover of a mouse that what is on it
        // does not, so that none of them reaches what lies under the sheet, as BottomAppBar
        // does for itself. It lies below the drag handlers' item, which see a press first;
        // a drag takes the press from it.
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            hoverEnabled: true
            // a MouseArea lets the wheel through unless it is told to take it
            onWheel: wheel => wheel.accepted = true
        }

        // The elevation's shadow (SS/res/values/tokens.xml:26-27), behind the surface
        ElevationShadow {
            anchors.fill: surfaceBox
            topLeftRadius: surfaceBox.topLeftRadius
            topRightRadius: surfaceBox.topRightRadius
            bottomLeftRadius: surfaceBox.bottomLeftRadius
            bottomRightRadius: surfaceBox.bottomRightRadius
            elevation: control.elevation
            color: control.Theme.colorScheme.shadow
        }

        // The container: square when docked (SS/res/values/tokens.xml:28), the corners
        // large, 16, on the inner side when modal (:31-33) and all round when detached (:29)
        Rectangle {
            id: surfaceBox

            readonly property real innerRadius: control.modal || control.detached ? SideSheetMotion.cornerSize : 0
            readonly property real outerRadius: control.detached ? SideSheetMotion.cornerSize : 0

            anchors.fill: parent
            color: control.backgroundColor
            topLeftRadius: layout.rightEdge ? surfaceBox.innerRadius : surfaceBox.outerRadius
            bottomLeftRadius: layout.rightEdge ? surfaceBox.innerRadius : surfaceBox.outerRadius
            topRightRadius: layout.rightEdge ? surfaceBox.outerRadius : surfaceBox.innerRadius
            bottomRightRadius: layout.rightEdge ? surfaceBox.outerRadius : surfaceBox.innerRadius

            // The drag (SS/SideSheetBehavior.java:837-885), across the sheet. Two handlers with
            // the style's slops of their devices, as the bottom sheet's (BottomSheet.qml): a
            // mouse or a touchpad after 1 px (flutter 3.47.9: gestures/constants.dart:103), a
            // finger or a pen after 18 px (gestures/constants.dart:65). The library's drag
            // helper takes the framework's touch slop of 8 dp for every pointer (VDH:1426-1442;
            // android frameworks/base 1cdfff555f4a: core/java/android/view/
            // ViewConfiguration.java:191); the style keeps one slop per device in all its parts.
            DragHandler {
                id: preciseDrag

                target: null
                enabled: dragHandlers.enabled
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                dragThreshold: 1
                yAxis.enabled: false
                onActiveChanged: dragHandlers.activeChanged(preciseDrag)
                onCentroidChanged: dragHandlers.centroidChanged(preciseDrag)
            }

            DragHandler {
                id: touchDrag

                target: null
                enabled: dragHandlers.enabled
                acceptedDevices: PointerDevice.TouchScreen | PointerDevice.Stylus
                dragThreshold: 18
                yAxis.enabled: false
                onActiveChanged: dragHandlers.activeChanged(touchDrag)
                onCentroidChanged: dragHandlers.centroidChanged(touchDrag)
            }

            // The velocity at the release, from the events' times (gesture/pointervelocity.h)
            ReleaseVelocity {
                id: releaseVelocity

                item: surfaceBox
            }

            QtObject {
                id: dragHandlers

                readonly property bool enabled: control.draggable && (!control.modal || (dialog.opened && !motion.closing))

                function activeChanged(handler: DragHandler): void {
                    if (handler.active)
                        motion.dragStarted(handler.centroid.scenePosition.x);
                    else
                        motion.dragEnded(releaseVelocity.x, releaseVelocity.y);
                }

                function centroidChanged(handler: DragHandler): void {
                    if (handler.active)
                        motion.dragMoved(handler.centroid.scenePosition.x);
                }
            }
        }

        // What lies inside the window's safe area (modal only)
        Item {
            id: inner

            x: layout.insetLeft
            y: layout.insetTop
            width: surface.width - layout.insetLeft - layout.insetRight
            height: surface.height - layout.insetTop - layout.insetBottom

            // The header (SITE): [back] headline [close], 24 at the start (16 with the back
            // button) and the end, 12 between the elements
            Item {
                id: header

                readonly property bool shown: control.headline !== ""

                width: inner.width
                height: header.shown ? Math.max(headlineLabel.height, closeButton.height, control.showBackButton ? backButton.height : 0) : 0
                visible: header.shown

                BackButton {
                    id: backButton

                    anchors.left: parent.left
                    anchors.leftMargin: SideSheetMotion.iconPadding
                    anchors.verticalCenter: parent.verticalCenter
                    visible: control.showBackButton
                    onClicked: control.backClicked()
                }

                Label {
                    id: headlineLabel

                    anchors.left: control.showBackButton ? backButton.right : parent.left
                    anchors.leftMargin: control.showBackButton ? SideSheetMotion.topSpacing : SideSheetMotion.contentPadding
                    anchors.right: closeButton.left
                    anchors.rightMargin: SideSheetMotion.topSpacing
                    anchors.verticalCenter: parent.verticalCenter
                    // the sheet has the headline as its name
                    Accessible.ignored: true
                    text: control.headline
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    // Title large in onSurfaceVariant (SITE, "Tokens & specs")
                    font: control.Theme.textTheme.titleLarge.font
                    lineHeight: control.Theme.textTheme.titleLarge.pixelLineHeight
                    color: control.Theme.colorScheme.onSurfaceVariant
                }

                CloseButton {
                    id: closeButton

                    anchors.right: parent.right
                    anchors.rightMargin: SideSheetMotion.contentPadding
                    anchors.verticalCenter: parent.verticalCenter
                    onClicked: control.close()
                }
            }

            // The content, inside the start and end padding of 24 (SITE)
            Item {
                id: contentBox

                x: SideSheetMotion.contentPadding
                y: header.height
                width: Math.max(0, inner.width - 2 * SideSheetMotion.contentPadding)
                height: Math.max(0, inner.height - header.height - actionsBar.height)
            }

            // The bottom actions (SITE): a bar of 72, the buttons 16 below its top, from 24 at
            // the start
            Item {
                id: actionsBar

                y: inner.height - actionsBar.height
                width: inner.width
                height: control.actions.length > 0 ? SideSheetMotion.actionsHeight : 0
                visible: control.actions.length > 0

                Row {
                    id: actionsRow

                    anchors.left: parent.left
                    anchors.leftMargin: SideSheetMotion.contentPadding
                    y: SideSheetMotion.actionsTopPadding
                    spacing: SideSheetMotion.actionsSpacing
                }
            }
        }
    }
}
