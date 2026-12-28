// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Drawer (drawer.dart:154) and the
// DrawerController that its Scaffold puts around it (drawer.dart:349; scaffold.dart:3119-3171),
// and the Material 3 defaults (generated/drawer_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive, which the Material library does not have for its drawer: which
// springs of the motion scheme open and close it, and what the surface does when it goes
// beyond open, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/NavigationDrawer.kt). Copyright 2021 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A modal drawer: a surface that comes in from a side of the window over a scrim. The
// references D and DEF below are drawer.dart and generated/drawer_defaults_m3.g.dart, ND is
// compose material3: NavigationDrawer.kt.
//
//     Drawer {
//         id: drawer
//
//         Column {
//             width: drawer.availableWidth
//             topPadding: drawer.SafeArea.margins.top
//
//             ListTile { width: parent.width; title: qsTr("Settings") }
//         }
//     }
//
//     drawer.open()
//
// The drawer of an app's destinations is NavigationDrawer, which is this one with a list.
//
// Why T.Popup and not T.Drawer (docs/decisions/0015): the type has the name and the properties
// of Qt's Drawer, but not its template. Qt's own drag has thresholds that are its own and that
// nothing can set (20 px to begin; 0.7, 0.3 and 300 px a second to settle; Qt 6.11.3:
// qquickdrawer.cpp, grabMouse() and handleRelease()), and interactive: false, which switches it
// off, switches off the tap on the scrim and Escape with it. Its position is kept between 0 and
// 1 (setPosition()), so nothing can go beyond open. The motion here is the popup's own, as in
// BottomSheet.
//
// From Qt's Drawer: open() and close(); edge; position, 0 closed to 1 open, read-only here;
// interactive, whether it can be dragged at all; dragMargin, the width of the strip at the
// edge in which a drag opens it, the source's edgeDragWidth (D:711-719): 20 and the window's
// inset at that side; opened() and closed(), closePolicy and what else a Popup has. Added
// properties, with the source's names:
// - alignment: Drawer.Start, the default, or Drawer.End, Scaffold.drawer and
//   Scaffold.endDrawer: the side in the direction of reading, so that a mirrored layout turns
//   it round (D:634-641, 695-703, 783-787). edge is bound to it; an app that sets edge has
//   that edge, whatever the direction, as with Qt's. The upper and the lower edge are not in
//   the source and are taken as the left one.
// - enableOpenDragGesture: a drag from the edge opens it (default true).
// - drawerBarrierDismissible: a tap on the scrim and Escape close it (default true;
//   D:775, scaffold.dart:3459-3476). Both are the popup's closePolicy, which an app may set
//   instead. The back button of Android closes the drawer in any case, as it takes the source's
//   history entry away (D:541-606); with a closePolicy of the app it does what Qt does with
//   that.
// - barrierColor: the source's scrimColor under the name it has in this style; the color
//   scheme's scrim at 32 % (DEF:20).
// - backgroundColor, surfaceContainerLow (DEF:17); elevation, 1 (DEF:11), which shows nothing
//   while shadowColor and surfaceTintColor are transparent as they are at first (DEF:23, 26);
//   radius, 16, of the two corners at the free side (DEF:31-42), in the place of shape and
//   endShape.
// - semanticLabel: the name for assistive technology, "Navigation menu" but on iOS and macOS,
//   where it is empty (D:273-282; material_localizations.dart:1113; English, for the app to
//   translate, docs/decisions/0018). The role is Dialog (D:299).
// - isDrawerOpen: what the source's onDrawerChanged tells (scaffold.dart:2403-2430): true from
//   the moment the drawer begins to open by itself and, while it is dragged, beyond the half.
//
// It is 304 wide (D:65), no wider than the window, and as high as the window (D:302). An app
// that sets width has that width, up to the window's. The surface reaches under the window's
// insets, as in the source; the content keeps out of them itself: at the top and at the bottom
// by the drawer's SafeArea, at the side by that of the window
// (Overlay.overlay.SafeArea.margins.left), since the drawer's own is counted from where the
// drawer is on its way.
//
// The scrim follows the position (D:757-759). A tap on it closes the drawer, a press that went
// further than 18 px does not (D:774-775; flutter: gestures/recognizer.dart:724-736).
//
// Dragging. Only where the platform is one of a phone (Theme.platform): with macOS, Linux and
// Windows neither the strip nor the open drawer can be dragged (D:706-709, 721-740, 798-800).
// Else a drag that begins in the strip takes the drawer out, and one that begins anywhere in
// the window moves it once it is there, also on the scrim (D:802-811). A press on a drawer that
// is on its way holds it there, and one that is no drag sends it on to the nearer end
// (D:608-622); one that is closing can be caught that way, and open() sends one that is held on
// at once (D:680-683). A control in the drawer that is itself dragged sideways, as a Slider,
// keeps its drags. Faster than 365 px/s it goes where the pointer was going, else to the nearer
// end (D:653-675). How it goes: drawermotion.h.
//
// Material 3 Expressive (docs/decisions/0032): open() moves it by the default spatial spring
// (ND:354) and close() by the fast effects spring (ND:355), in the place of the source's fling.
// The expressive one takes the drawer a little beyond open; the surface then still begins at
// the window's edge and the content moves with it, as Compose scales its surface up and its
// content back (ND:867-874, 887-899). The scrim follows the drawer there too (ND:391), and one
// that a drag let go settles as with Material 3 (drawermotion.h).
//
// Keys and focus are those of a modal popup: the open drawer has the focus, Tab stays in it,
// and the focus goes back to where it was when it closes.
//
// Part, for measuring and tests: background is the surface where it is at the moment.
//
// Known deviations from the source:
// - The source's Scaffold lets one of its two drawers be open: openDrawer() closes an open end
//   drawer (scaffold.dart:2447-2471). Here each is a popup of its own; an app that opens one
//   while the other is open closes that itself.
// - A drag from the edge shows the popup when it begins: opened() comes then, and closed() when
//   the drawer goes back in. isDrawerOpen tells what the source does.
// - isDrawerOpen follows the half in every drag; the source tells nothing when a drag passes
//   the half on the side the drag before it ended (D:643-651, _previouslyOpened).
// - The scrim has no name for assistive technology (D:776-778), as the other scrims of the
//   style; Escape closes the drawer.
// - The content stays while the drawer is closed and keeps its state, a text in a field or an
//   open ExpansionTile; the source takes its child away (D:721-740) and builds it anew.
// - The content is not cut at the round corners (clipBehavior, Clip.hardEdge, DEF:11).
// - Not ported: DrawerHeader and UserAccountsDrawerHeader, DrawerTheme, shape as any shape,
//   dragStartBehavior, the drawer that is open from the start (isDrawerOpen of the
//   DrawerController), Scaffold itself; of Compose the dismissible and the permanent drawer
//   (ND:489, 613) and the predictive back gesture (ND:900-960).
T.Popup {
    id: control

    // DrawerAlignment (D:38-50)
    enum Alignment {
        Start,
        End
    }

    property int alignment: Drawer.Start
    property int edge: (control.alignment === Drawer.End) !== inner.mirrored ? Qt.RightEdge : Qt.LeftEdge
    property bool interactive: true
    // D:66, 711-719
    property real dragMargin: 20 + (inner.rightEdge ? inner.insetRight : inner.insetLeft)
    property bool enableOpenDragGesture: true
    property bool drawerBarrierDismissible: true

    property color barrierColor: Qt.rgba(control.Theme.colorScheme.scrim.r, control.Theme.colorScheme.scrim.g, control.Theme.colorScheme.scrim.b, 0.32) // DEF:20
    property color backgroundColor: control.Theme.colorScheme.surfaceContainerLow // DEF:17
    property real elevation: Elevations.level1 // DEF:11
    property color shadowColor: "#00000000" // DEF:26
    property color surfaceTintColor: "#00000000" // DEF:23
    property real radius: 16 // DEF:31-42
    // D:273-282, material_localizations.dart:1113
    property string semanticLabel: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? "" : qsTr("Navigation menu")

    readonly property real position: motion.position
    readonly property bool isDrawerOpen: motion.drawerOpen

    // Popup's open(), and as the source's one that sends a drawer on that is out already, also
    // while a pointer holds it (D:680-683)
    function open(): void {
        if (!control.visible || inner.closing) {
            motion.write(control, "visible", true);
            return;
        }
        inner.held = false;
        motion.open();
    }

    QtObject {
        id: inner

        readonly property Item overlay: control.T.Overlay.overlay
        // The item of the popup, which the surface and the content lie in
        readonly property Item popupItem: control.contentItem ? control.contentItem.parent : null
        // The popup's item is no child of the parent, whose mirroring it gets here
        readonly property bool parentMirrored: control.parent !== null && control.parent.LayoutMirroring.enabled
        readonly property bool mirrored: control.mirrored || inner.parentMirrored
        readonly property bool rightEdge: control.edge === Qt.RightEdge
        readonly property real roomWidth: inner.overlay ? inner.overlay.width : 0
        readonly property real roomHeight: inner.overlay ? inner.overlay.height : 0
        readonly property real insetLeft: inner.overlay ? inner.overlay.SafeArea.margins.left : 0
        readonly property real insetRight: inner.overlay ? inner.overlay.SafeArea.margins.right : 0
        // D:706-709
        readonly property bool drags: control.interactive && (control.Theme.platform === Theme.Android || control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.Fuchsia)
        // 1 where the way to open goes to the right (_directionFactor, D:634-641)
        readonly property int direction: inner.rightEdge ? -1 : 1
        // How far the drawer is beyond open, with Material 3 Expressive
        readonly property real beyond: Math.max(0, motion.value - 1) * control.width

        // From aboutToHide() until it is hidden or shown again
        property bool closing: false
        // The pointer brings the drawer in or back: the popup opens for it, without a way
        property bool taking: false
        // settle() has sent it out already
        property bool settling: false
        // A press stopped the drawer, or a drag moves it
        property bool held: false
        // The last press went further than a tap may
        property bool tapLost: false
        // The width without the window's limit, whether that is more than the window has, and
        // whether the limit is written
        property real wantedWidth: 0
        property bool tooWide: false
        property bool fitting: false
        property int enterTime: 1
        property int exitTime: 1

        // The place: a translation of the popup's item, which Qt keeps in the middle of the
        // window (anchors.centerIn), as the side sheet's (SideSheet.qml)
        readonly property Translate shift: Translate {
            x: (inner.rightEdge ? inner.roomWidth - motion.value * control.width : (motion.value - 1) * control.width) - (inner.roomWidth - control.width) / 2
        }

        // The pointer has the drawer: one that is not there, or on its way out, is shown again
        function take(): void {
            motion.hold();
            inner.held = true;
            if (control.visible && !inner.closing)
                return;
            inner.taking = true;
            control.open();
            inner.taking = false;
        }

        // _handleDragDown (D:608-611)
        function pressed(): void {
            if (motion.moving)
                inner.take();
        }

        // _handleDragCancel (D:613-622), only for one that the press stopped; the tap may have
        // closed the drawer
        function released(): void {
            if (inner.held && !inner.closing)
                inner.letGo(0);
            inner.held = false;
        }

        // _move (D:643-651)
        function moved(delta: real): void {
            if (!control.visible || inner.closing)
                inner.take();
            if (control.width > 0)
                motion.move(delta * inner.direction / control.width);
        }

        // _settle (D:653-675)
        function letGo(velocity: real): void {
            inner.held = false;
            if (!control.visible || inner.closing || motion.settle(velocity * inner.direction, control.width))
                return;
            inner.settling = true;
            control.close();
            inner.settling = false;
        }

        // The width of the app, or the window's when that is less (D:302, in the constraints of the
        // window). It is written over the app's, whose binding stays (DrawerMotion.write()). A
        // width of the app that becomes exactly the window's while that is laid over it changes
        // nothing and gives no signal: when the window grows, the app's width before that counts.
        function fit(): void {
            const tooWide = inner.roomWidth > 0 && inner.wantedWidth > inner.roomWidth;
            if (!tooWide && !inner.tooWide)
                return;
            inner.tooWide = tooWide;
            inner.fitting = true;
            motion.write(control, "width", tooWide ? inner.roomWidth : inner.wantedWidth);
            inner.fitting = false;
        }

        // The width changed, by the app unless fit() did it
        function widthWritten(): void {
            if (inner.fitting)
                return;
            inner.wantedWidth = control.width;
            inner.fit();
        }

        function tellName(): void {
            if (!inner.popupItem)
                return;
            inner.popupItem.Accessible.role = Accessible.Dialog;
            inner.popupItem.Accessible.name = control.semanticLabel;
        }

        onPopupItemChanged: inner.tellName()
        onRoomWidthChanged: inner.fit()
    }

    DrawerMotion {
        id: motion
    }

    // Over the open drawer and its scrim (D:802-811), under the drawer's content, whose presses
    // it sees all the same
    DrawerDrag {
        parent: inner.popupItem
        z: -1
        anchors.fill: parent
        reach: Math.max(inner.roomWidth, inner.roomHeight)
        rivals: inner.popupItem
        handling: inner.drags && control.visible
        onPressed: inner.pressed()
        onReleased: inner.released()
        onStarted: inner.take()
        onMoved: delta => inner.moved(delta)
        onEnded: velocity => inner.letGo(velocity)
    }

    // How far a press goes, on the scrim too: the tap recognizer gives up beyond 18 px, with a
    // mouse as with a finger (flutter: gestures/recognizer.dart:668, 724-736,
    // gestures/constants.dart:65)
    Item {
        parent: inner.popupItem
        z: -1
        anchors.fill: parent

        PointHandler {
            id: tap

            enabled: control.visible
            margin: Math.max(inner.roomWidth, inner.roomHeight)
            onActiveChanged: {
                if (tap.active)
                    inner.tapLost = false;
            }
            onTranslationChanged: {
                const from = tap.point.scenePressPosition;
                const to = tap.point.scenePosition;
                if (Math.hypot(to.x - from.x, to.y - from.y) > 18)
                    inner.tapLost = true;
            }
        }
    }

    // Not a matter of drawerBarrierDismissible (D:541-606); when that is true the popup does it
    Connections {
        function onBackPressed(event: KeyEvent): void {
            event.accepted = true;
            control.close();
        }

        target: inner.popupItem !== null && !control.drawerBarrierDismissible ? inner.popupItem.Keys : null
    }

    // The strip at the edge while the drawer is closed (D:721-737), above the page and below the
    // popups of the window (Qt 6.11.3: qquickoverlay.cpp, the z 1000001). A drag that began in
    // it keeps it.
    DrawerDrag {
        id: strip

        readonly property bool waiting: inner.drags && control.enableOpenDragGesture && control.enabled && !control.visible && control.parent !== null && control.parent.visible

        parent: inner.overlay ? inner.overlay.parent : null
        z: 1000000
        x: inner.rightEdge ? inner.roomWidth - strip.width : 0
        width: Math.max(0, control.dragMargin)
        height: inner.roomHeight
        visible: strip.waiting || strip.dragging
        handling: strip.waiting || strip.dragging
        rivals: strip.parent
        onStarted: inner.take()
        onMoved: delta => inner.moved(delta)
        onEnded: velocity => inner.letGo(velocity)
    }

    Binding {
        target: inner.popupItem ? inner.popupItem.LayoutMirroring : null
        property: "enabled"
        value: true
        when: inner.parentMirrored
    }

    Binding {
        target: inner.popupItem ? inner.popupItem.LayoutMirroring : null
        property: "childrenInherit"
        value: true
        when: inner.parentMirrored
    }

    Binding {
        target: inner.popupItem
        property: "transform"
        value: inner.shift
    }

    anchors.centerIn: inner.overlay
    implicitWidth: Math.min(304, inner.roomWidth) // D:65, 302
    height: inner.roomHeight
    padding: 0
    // The surface begins at the window's edge also while the drawer is beyond open
    leftInset: inner.rightEdge ? 0 : -inner.beyond
    rightInset: inner.rightEdge ? -inner.beyond : 0
    // docs/decisions/0010
    popupType: T.Popup.Item
    modal: true
    focus: true
    closePolicy: !control.drawerBarrierDismissible ? T.Popup.NoAutoClose : inner.tapLost ? T.Popup.CloseOnEscape : T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside

    onSemanticLabelChanged: inner.tellName()
    onWidthChanged: inner.widthWritten()
    Component.onCompleted: {
        inner.tellName();
        if (!inner.tooWide)
            inner.wantedWidth = control.width;
        inner.fit();
    }

    onAboutToShow: {
        inner.closing = false;
        if (!inner.taking)
            motion.open();
        inner.enterTime = Math.max(1, inner.taking ? 1 : motion.duration);
    }
    onAboutToHide: {
        inner.closing = true;
        inner.held = false;
        if (!inner.settling)
            motion.close();
        inner.exitTime = Math.max(1, motion.duration);
    }
    onClosed: {
        inner.closing = false;
        motion.reset();
    }

    // The times that Qt needs for opened() and closed(); what moves is the motion's
    enter: Transition {
        PauseAnimation {
            duration: inner.enterTime
        }
    }
    exit: Transition {
        PauseAnimation {
            duration: inner.exitTime
        }
    }

    background: Rectangle {
        id: surface

        color: ElevationOverlay.applySurfaceTint(control.backgroundColor, control.surfaceTintColor, control.elevation)
        topLeftRadius: inner.rightEdge ? control.radius : 0
        bottomLeftRadius: surface.topLeftRadius
        topRightRadius: inner.rightEdge ? 0 : control.radius
        bottomRightRadius: surface.topRightRadius

        ElevationShadow {
            z: -1
            anchors.fill: parent
            topLeftRadius: surface.topLeftRadius
            topRightRadius: surface.topRightRadius
            bottomLeftRadius: surface.bottomLeftRadius
            bottomRightRadius: surface.bottomRightRadius
            elevation: control.elevation
            color: control.shadowColor
            visible: control.shadowColor.a > 0
        }
    }

    // The scrim takes presses until the drawer is hidden: the source's has no route that would
    // take it out of their way while it closes, as the other scrims of the style are
    T.Overlay.modal: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: motion.position
        containmentMask: null
    }

    T.Overlay.modeless: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
        driven: true
        share: motion.position
        containmentMask: null
    }
}
