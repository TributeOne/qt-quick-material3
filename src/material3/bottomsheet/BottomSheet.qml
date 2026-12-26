// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the modal bottom sheet of its showModalBottomSheet
// (bottom_sheet.dart:1386-1448), with its ModalBottomSheetRoute (bottom_sheet.dart:938),
// _ModalBottomSheet (bottom_sheet.dart:679), BottomSheet (bottom_sheet.dart:286-459) and
// _DragHandle (bottom_sheet.dart:465), and the Material 3 defaults
// (generated/bottom_sheet_defaults_m3.g.dart); and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the modal route around it (widgets/routes.dart)
// and the vertical drag (gestures/monodrag.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive, which the Material library does not have for its bottom sheet:
// which springs of the motion scheme move the sheet and its scrim, and what the surface does
// when the sheet rises beyond open, from Material's library for Jetpack Compose, Compose
// Material 3 1.5.0 (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/BottomSheet.kt, ModalBottomSheet.kt, SheetDefaults.kt,
// Scrim.kt), and what the anchors under that sheet do with a drag, with a sheet that is on
// its anchor and with the settling of one that was let go, from Compose Foundation 1.12.0
// (commonMain/androidx/compose/foundation/gestures/AnchoredDraggable.kt,
// gestures/snapping/SnapFlingBehavior.kt). Copyright 2026 The
// Android Open Source Project. Copyright 2024 The Android Open Source Project. Copyright 2023
// The Android Open Source Project. Copyright 2022 The Android Open Source Project. Used under
// the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all
// changes are part of this project (BSD-3-Clause, see LICENSE).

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
// Material 3 Expressive (docs/decisions/0032). The source's sheet has no form of that level;
// Compose's moves by the springs of the motion scheme. Here, when the sheet's theme has that
// level at the moment a way begins, with the numbers of Springs for Theme.motionScheme (the
// references are compose material3: BS BottomSheet.kt, MB ModalBottomSheet.kt, SD
// SheetDefaults.kt, SC Scrim.kt; FD is compose foundation 1.12.0:
// gestures/AnchoredDraggable.kt, SF the same library's gestures/snapping/SnapFlingBehavior.kt):
// - the sheet opens by the default spatial spring (show(), SD:289 with BS:135, 139): the share
//   of it that is above the bottom edge is that spring's from where it is to 1, in the place
//   of the 250 ms along legacyDecelerate. The expressive spring takes it a little beyond
//   open; the surface then reaches down to the bottom edge, and the content rises with the
//   sheet, as Compose scales its surface up and its content back (SD:758-782). opened()
//   comes when the spring rests. Until then the sheet takes no drag, as Compose's takes none
//   before it has settled where it is shown (BS:332 with SD:198-202): so the way up is not
//   broken off, and the time of the opening, which Qt wants when it begins, is the spring's.
// - it closes by the fast effects spring (hide(), SD:303 with BS:136, 140), which does not go
//   beyond its end, in the place of the 200 ms; closed() comes when the spring rests.
// - a sheet that a drag lets go is taken by the default spatial spring, up or down, with the
//   velocity of the release (BS:137, 141, 208-216, 253). That velocity is the one of
//   Compose's own tracker, a fit over the last events of the press
//   (gesture/composevelocity.h), not Qt's estimate, which the sheet of Material 3 keeps;
//   BottomSheetMotion.handedVelocity() hands it over: none where the source's rule and
//   Compose's fling disagree, and none of the spring at all for a sheet that is let go on its
//   end, open and at rest, whatever the velocity (FD:1344-1346). Whether it closes stays the
//   source's rule (700 px/s, or below the half), decided with the tracker's velocity, and
//   so does the drag itself: the sheet is the pointer's, between closed and open (FD:1235),
//   without a spring. The spring has the sheet from where the pointer left it.
// - what settles a sheet that was let go is over where the sheet reaches its end, on the end
//   itself: Compose's settle is a scroll that the anchors keep in range (FD:465-468), and it
//   ends when it comes to the anchor (SF:354-366). So a sheet that a drag let go never goes
//   beyond open, with either scheme; only one that opens does.
// - a sheet that a drag throws down is closed when it has reached the edge and the scrim has
//   gone. Compose dismisses its sheet at the edge (BS:253-255), and its scrim with it.
// - the scrim has the share of the default effects spring (MB:146-150), kept between 0 and 1
//   (SC:76): to 1 when the sheet opens, to 0 when it closes. Compose's goes as soon as the
//   sheet's target is hidden (MB:143-145), which a drag makes it before it lets go; here that
//   is where the source's rule would close the sheet, below the half, and it comes back above
//   it. With Material 3 the scrim follows the sheet.
// - a way that changes on the way bends: the springs go on with the velocity they have. They
//   rest on their ends themselves.
// - a level that changes while the sheet is shown holds from the next way on: an opening, a
//   closing, a drag. The scrim of a sheet that goes over to Material 3 stays its spring's
//   until it rests on the share the route shows, so it does not step.
// The springs are made when the sheet first moves with that level (SpringParts); a sheet of
// Material 3 has none. Compose's sheet counts in pixels and has anchors of its own (56 dp and
// 125 dp a second decide where a drag settles); here the number is the source's, the share
// above the edge, so a spring rests when it is within a thousandth of the sheet's height.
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
//   useRootNavigator, anchorPoint and the display features, the bottom sheet of
//   showBottomSheet (the Scaffold's persistent one is StandardBottomSheet) and the
//   BottomSheet widget alone.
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
    readonly property Item dragHandleItem: surface.dragHandleItem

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

        // Material 3 Expressive (see above). The springs of the sheet and of the scrim, null
        // until the sheet first moves with that level,
        property SpringMotion place: null
        property SpringMotion scrim: null
        // whether each has what it moves at the moment: the sheet's not while it is dragged,
        property bool sprung: false
        property bool scrimSprung: false
        // whether Compose's tracker follows the presses on the sheet, for the velocity a
        // spring is handed: from the showing of a sheet of that level on,
        property bool watching: false
        // from aboutToShow() until it is open: Compose's sheet takes no drag before it has
        // settled where it is shown (BS:332 with SD:198-202),
        property bool opening: false
        // a drag let the sheet go so that it closes, with this velocity in shares a second,
        property bool thrown: false
        property real thrownVelocity: 0
        // and the milliseconds after which the spring of an opening and of a closing rests,
        // which the transitions take
        property int enterTime: BottomSheetMotion.enterDuration
        property int exitTime: 0

        readonly property real value: motion.sprung ? motion.place.value : BottomSheetMotion.value(motion.progress, motion.split)

        // The share of the barrier color's opacity that is shown: the scrim's spring, kept
        // between 0 and 1 (SC:76), or the route's value along its curve
        function barrierShare(): real {
            return motion.scrimSprung ? Math.max(0, Math.min(1, motion.scrim.value)) : BottomSheetMotion.barrierShare(motion.progress);
        }

        function expressive(): bool {
            return control.Theme.styleVariant === Theme.Material3Expressive;
        }

        function spring(role: int): springDescription {
            return Springs.spring(control.Theme.motionScheme, role);
        }

        // The springs take the sheet and the scrim from where they are shown
        function takeOver() {
            if (motion.place === null) {
                motion.place = SpringParts.motion.createObject(control) as SpringMotion;
                motion.scrim = SpringParts.motion.createObject(control) as SpringMotion;
            }
            run.stop();
            if (!motion.sprung) {
                motion.place.value = motion.value;
                motion.sprung = true;
            }
            if (!motion.scrimSprung) {
                motion.scrim.value = motion.barrierShare();
                motion.scrimSprung = true;
            }
        }

        // The sheet is the controller's of Material 3, from where it is shown, between closed
        // and open
        function letGoOfSheet() {
            if (!motion.sprung)
                return;
            const shown = Math.max(0, Math.min(1, motion.place.value));
            motion.place.stop();
            motion.split = 1;
            motion.progress = shown;
            motion.sprung = false;
        }

        // Material 3: nothing is a spring's
        function letGo() {
            if (motion.sprung) {
                motion.letGoOfSheet();
                // at an end no curve makes a jump: the one of a sheet that was not dragged
                if (motion.progress === 0 || motion.progress === 1)
                    motion.split = 0;
            }
            // The scrim is the route's again where that makes no step: at rest, on the share
            // the route would show. Until then it stays its spring's and is aimed as before.
            if (motion.scrimSprung && !motion.scrim.running && motion.scrim.value === BottomSheetMotion.barrierShare(motion.progress))
                motion.scrimSprung = false;
        }

        // A drag takes the sheet. One of Material 3 Expressive that is on its way stops where
        // it is
        function grab() {
            if (!motion.expressive())
                motion.letGo();
            if (motion.sprung) {
                // Between closed and open (FD:1235): a sheet can be a hair beyond open when
                // it becomes the pointer's, since the pause that ends its opening for Qt can
                // be over a picture before the spring rests
                motion.place.value = Math.max(0, Math.min(1, motion.place.value));
                motion.progress = motion.place.value;
            }
            // the route animation itself (bottom_sheet.dart:764-773)
            motion.split = 1;
        }

        // The scrim to shown or to gone, unless it goes there already (MB:143-150)
        function aimScrim(shown: bool) {
            const target = shown ? 1 : 0;
            if (motion.scrim.target === target)
                return;
            motion.scrim.spring = motion.spring(Springs.DefaultEffects);
            motion.scrim.animateTo(target);
        }

        // aboutToShow(): show() (SD:289), the sheet by showMotionSpec (BS:135, 139)
        function prepareShow() {
            motion.closing = false;
            motion.thrown = false;
            if (!motion.expressive()) {
                motion.letGo();
                if (motion.scrimSprung)
                    motion.aimScrim(true);
                motion.opening = false;
                motion.watching = false;
                motion.enterTime = BottomSheetMotion.enterDuration;
                return;
            }
            motion.takeOver();
            motion.opening = true;
            motion.watching = true;
            // a sheet that opens goes beyond open and comes back
            motion.place.stopAtEnd = false;
            motion.place.spring = motion.spring(Springs.DefaultSpatial);
            motion.enterTime = Math.max(1, motion.place.restTime(motion.place.value, 1, motion.place.velocity));
            motion.place.animateTo(1);
            motion.aimScrim(true);
        }

        // aboutToHide(): hide() (SD:303), the sheet by hideMotionSpec (BS:136, 140), or what
        // settles a sheet that a drag let go (BS:137, 141, 253)
        function prepareHide() {
            motion.closing = true;
            motion.opening = false;
            const thrown = motion.thrown;
            motion.thrown = false;
            if (!motion.expressive()) {
                motion.letGo();
                if (motion.scrimSprung)
                    motion.aimScrim(false);
                return;
            }
            motion.takeOver();
            motion.aimScrim(false);
            motion.place.spring = motion.spring(thrown ? Springs.DefaultSpatial : Springs.FastEffects);
            const velocity = thrown ? motion.thrownVelocity : motion.place.velocity;
            // what settles a sheet that was let go is over at the edge (SF:354-366); hide()
            // is a spring that does not go beyond its end
            motion.place.stopAtEnd = thrown;
            let time = motion.place.restTime(motion.place.value, 0, velocity);
            if (thrown) {
                // The sheet is closed when it has reached the edge, where its way is over,
                // and the scrim has gone. (Compose dismisses its sheet at the edge,
                // BS:253-255, and its scrim with it, on its way or not.)
                const out = motion.place.passTime(motion.place.value, 0, velocity);
                const gone = motion.scrim.running ? motion.scrim.restTime(motion.scrim.value, 0, motion.scrim.velocity) : 0;
                time = Math.max(out, gone);
            }
            motion.exitTime = Math.max(1, time);
            motion.place.animateTo(0, velocity);
        }

        // A new sheet (the source pushes a new route): the controller runs forward from 0,
        // where closed() has left it; one that was closing has not come there yet
        function begin() {
            // a spring has it (prepareShow)
            if (motion.sprung)
                return;
            run.from = motion.progress;
            run.to = 1;
            run.duration = BottomSheetMotion.forwardDuration(motion.progress);
            run.restart();
        }

        // controller.forward() from where the progress is, after a drag that does not
        // close (bottom_sheet.dart:344, 806, 775-797)
        function forward() {
            if (motion.scrimSprung)
                motion.aimScrim(true);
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

    // The drag (bottom_sheet.dart:289-352), on the surface (VerticalDrag in the background);
    // whether a drag may begin is decided at the press.
    QtObject {
        id: drag

        // Whether a press on the surface at (x, y) is on a part that does not move the
        // sheet: a Flickable that scrolls, or, without enableDrag, anything but the drag
        // handle
        function blockedAt(x: real, y: real): bool {
            if (motion.closing || motion.opening)
                return true;
            if (!control.enableDrag)
                return !surface.inHandle(x, y);
            const content = control.contentItem;
            const inContent = content.mapFromItem(control.background, x, y);
            return surfaceDrag.inScrollable(content, inContent.x, inContent.y);
        }

        // value -= primaryDelta / height (bottom_sheet.dart:305-315)
        function moved(delta: real) {
            if (motion.closing || delta === 0 || control.height <= 0)
                return;
            run.stop();
            // the level changed while the sheet is held
            if (motion.sprung && !motion.expressive())
                motion.letGo();
            if (motion.sprung) {
                // the sheet of Material 3 Expressive, held where its spring left it, between
                // closed and open (FD:1235)
                motion.place.value = Math.max(0, Math.min(1, motion.place.value - delta / control.height));
                motion.progress = motion.place.value;
            } else {
                motion.progress = Math.max(0, Math.min(1, motion.progress - delta / control.height));
            }
            // the scrim of Material 3 Expressive goes where the sheet would close (MB:143-145)
            if (motion.scrimSprung)
                motion.aimScrim(!BottomSheetMotion.closesOnRelease(motion.progress, 0));
        }

        // bottom_sheet.dart:317-352, 799-823
        function ended(velocity: real) {
            if (motion.closing)
                return;
            if (!motion.expressive() || control.height <= 0) {
                // Material 3: the source's rule with Qt's estimate of the velocity
                const closes = BottomSheetMotion.closesOnRelease(motion.progress, velocity);
                motion.letGo();
                if (closes)
                    control.close();
                else
                    motion.forward();
                return;
            }
            // Material 3 Expressive: the default spatial spring takes the sheet from where
            // the pointer left it, with the velocity of the release (BS:208-216, 220-253) as
            // Compose's tracker has it (gesture/composevelocity.h), which the source's rule
            // decides by too. A sheet whose level changed while it is shown was not watched:
            // it has Qt's estimate once.
            const tracked = motion.watching ? surfaceDrag.trackedVelocity : velocity;
            const closes = BottomSheetMotion.closesOnRelease(motion.progress, tracked);
            motion.takeOver();
            const handed = -BottomSheetMotion.handedVelocity(tracked, motion.progress * control.height, closes) / control.height;
            // What settles a sheet that was let go is over where the sheet reaches its end,
            // and does not go beyond it (SF:354-366 with FD:465-468)
            motion.place.stopAtEnd = true;
            if (closes) {
                motion.thrown = true;
                motion.thrownVelocity = handed;
                control.close();
                return;
            }
            motion.aimScrim(true);
            // on its anchor it is not animated, whatever the velocity (FD:1344-1346)
            if (motion.place.value === 1)
                return;
            motion.place.spring = motion.spring(Springs.DefaultSpatial);
            motion.place.animateTo(1, handed);
        }
    }

    NoPointer {
        id: noPointer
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
    // The surface reaches down to the bottom edge while the sheet of Material 3 Expressive is
    // beyond open, which it is only on its way open, by what it is beyond (SD:758-764). A press on that part of the surface is
    // one on the sheet, not one beside it
    // (tests/auto/bottomsheet/tst_bottomsheetspring.cpp).
    bottomInset: motion.sprung ? -Math.max(0, motion.place.value - 1) * control.height : 0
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

    onAboutToShow: motion.prepareShow()
    onAboutToHide: motion.prepareHide()
    onOpened: {
        motion.closing = false;
        motion.opening = false;
    }
    onClosed: {
        motion.closing = false;
        run.stop();
        motion.progress = 0;
        motion.split = 0;
        if (motion.place !== null) {
            motion.place.value = 0;
            motion.scrim.value = 0;
        }
        motion.sprung = false;
        motion.scrimSprung = false;
        motion.opening = false;
    }

    // The route's controller forward from 0 in 250 ms (bottom_sheet.dart:29, 1164-1168);
    // with Material 3 Expressive the time of the sheet's spring
    enter: Transition {
        SequentialAnimation {
            ScriptAction {
                script: motion.begin()
            }
            PauseAnimation {
                duration: motion.enterTime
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
                // with Material 3 Expressive the time of the sheet's spring
                duration: motion.sprung ? motion.exitTime : BottomSheetMotion.reverseDuration(motion.progress)
            }
        }
    }

    // The Material (bottom_sheet.dart:417-424) with the drag handle (BottomSheetSurface)
    background: BottomSheetSurface {
        id: surface

        color: control.backgroundColor
        showDragHandle: control.showDragHandle
        dragHandleName: qsTr("Dismiss") // material_localizations.dart:1239
        onDismissRequested: control.close()

        // The drag of the sheet: after 1 px with a mouse or a touchpad, after 18 px with a
        // finger or a pen (VerticalDrag)
        VerticalDrag {
            id: surfaceDrag

            handling: !motion.closing
            // with Material 3 Expressive the release has the velocity of Compose's tracker
            watching: motion.watching
            tracker: ReleaseVelocity.Compose
            onPressed: (x, y) => surfaceDrag.blocked = drag.blockedAt(x, y)
            // the route animation itself (bottom_sheet.dart:764-773); a sheet that a spring
            // has is the pointer's from where it is
            onStarted: motion.grab()
            onMoved: delta => drag.moved(delta)
            onEnded: velocity => drag.ended(velocity)
        }
    }

    T.Overlay.modal: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: motion.scrimSprung ? Math.max(0, Math.min(1, motion.scrim.value)) : BottomSheetMotion.barrierShare(motion.progress)
    }

    T.Overlay.modeless: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: motion.scrimSprung ? Math.max(0, Math.min(1, motion.scrim.value)) : BottomSheetMotion.barrierShare(motion.progress)
    }
}
