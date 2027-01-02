// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Tooltip (tooltip.dart:121), and from the
// Flutter framework 3.47.9 (https://github.com/flutter/flutter): the RawTooltip it is built
// on (widgets/raw_tooltip.dart:237).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which spring of the motion scheme fades a tooltip, from
// Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/Tooltip.kt). Copyright 2023 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A short text that tells what a control does, shown near it while a mouse is over it or
// after a long press of a finger: the source's Tooltip. An extra type of this style
// (docs/decisions/0015); Qt's attached ToolTip is not styled and stays Qt's.
//
//     OutlinedButton {
//         text: qsTr("Later")
//
//         Tooltip {
//             message: qsTr("Remind me in an hour")
//         }
//     }
//
// The tooltip belongs to the item it is declared in, its target (the source's child). It
// is a popup of the window that takes no pointer, no key and no focus, and closes by
// nothing beside it but what is described here.
//
// Properties, with the source's names and defaults (tooltip.dart:426-436):
// - message: the text. Plain text; without one nothing is shown (tooltip.dart:545-547).
// - target: the item the tooltip is shown for; the parent by default. The tooltip takes
//   the Theme of its parent (docs/decisions/0017).
// - waitDuration: how long the mouse has to rest over the target before the tooltip shows,
//   0 ms. showDuration: how long it stays after a long press or a tap is released,
//   1500 ms. exitDuration: how long it stays after the mouse left, 100 ms.
// - preferBelow and verticalOffset: where it is placed (below).
// - triggerMode: what a finger or a stylus does: Tooltip.LongPress (the default),
//   Tooltip.Tap or Tooltip.Manual (nothing). The mouse shows it in every mode
//   (raw_tooltip.dart:349-356).
// - enableTapToDismiss: whether a press anywhere hides it, true.
// - excludeFromSemantics: see Assistive technology.
// triggered() is the source's onTriggered: emitted when a long press or a tap shows it, not
// for the mouse (raw_tooltip.dart:373-389). From Qt: open() shows it as the source's
// ensureTooltipVisible() does (raw_tooltip.dart:781-789), until something hides it;
// close() hides it with its fade.
//
// What shows and hides it (raw_tooltip.dart:586-769):
// - The mouse (and the pointer of a touch pad), by HoverSensor's rule, never a finger:
//   entering the target shows it after waitDuration, and hides every other tooltip that no
//   mouse keeps, in which case it shows at once; leaving hides it after exitDuration.
// - A finger or a stylus held still (within 18 px) on the target for 500 ms shows it in
//   the mode LongPress; lifted, it stays showDuration. The press is taken from what it
//   was on: a button below is not clicked; it is told of a canceled press when the finger
//   is lifted (tooltipcoordinator.h). Lifted earlier or moved further, the tooltip hides.
// - In the mode Tap a tap shows it for showDuration, unless the target took the tap
//   itself, as a button does: then the button is clicked and the tooltip hides.
// - A press anywhere in the window, by any pointer, hides it (when enableTapToDismiss),
//   also one by the mouse that hovers it, which shows it again only after leaving and
//   entering again; a finger's press on the target is the long press's or the tap's.
// - A disabled target shows it as an enabled one does, for the mouse and the finger.
// - Escape hides every tooltip that is shown when no item with the focus takes the key.
// - Only one is shown at a time for the mouse (see above).
// - Where the target's Theme.tooltips is false, no pointer shows it and a long press is the
//   target's; open() still does. Turned off while it is shown, it hides.
//
// Look (tooltip.dart:492-515, 548-594): a box with the radius 4, grey 700 at 90 % in a
// light theme and white at 90 % in a dark one, the message in bodyMedium in white or black
// at 12 on desktop platforms and 14 on phones, the paddings 8 x 4 on desktop platforms and
// 16 x 4 on phones, at least 24 or 32 high with the line in the middle. The message wraps
// at the width of the window; the lines begin at the start edge. It fades in in 150 ms and
// out in 75 ms (TooltipMotion).
//
// Place: 24 below the center of the target where it fits, else above, at least 10 from the
// window's edges, centered on the target where the window leaves room
// (TooltipMotion.position()). It is placed when it opens and when the target, the tooltip
// or the window change their size, or the target its place in its parent.
//
// Assistive technology: the message is the target's Accessible.description, Qt's
// counterpart of the source's semantic tooltip (tooltip.dart:601-604, 620;
// raw_tooltip.dart:866-873), unless excludeFromSemantics. A description the app gave the
// target is replaced while the tooltip has a message, and comes back without one. While it
// is shown, the line of the message is a text of its own, as in the source, and the popup
// around it is nothing: no dialog opens.
//
// Parts, read-only, for measuring and tests: background is the box, labelItem the lines
// of the message.
//
// Known deviations from the source:
// - The tooltip is in the overlay of its window, above the window's content and the popups
//   opened before it; the source's is in the nearest Overlay.
// - It is not moved while it is shown when an ancestor of the target moves (a list that
//   scrolls); the source lays it out in every frame.
// - A finger on a disabled target: Qt Quick gives a disabled item and what is in it no
//   touch, so the nearest ancestor that is enabled is watched for it. What lies over the
//   target in that ancestor does not keep the finger from the tooltip, and what lies below
//   the target gets the press, which a long press cancels.
// - The press of a button below a long press is canceled when the finger is lifted, not at
//   the moment the long press is recognized: the button shows its press until then
//   (tooltipcoordinator.h). Only items lose the press; a handler that took the finger
//   exclusively keeps it.
// - Nested tooltips: the source's inner tooltip keeps the hover from the outer one
//   (raw_tooltip.dart:158-210). Here both are hovered.
// - A stylus does not hover (as with HoverSensor).
// - Not ported: richMessage, decoration, textStyle, textAlign, padding, margin,
//   constraints (and height), mouseCursor, ignorePointer (the tooltip never takes a
//   pointer), showOnFocus, positionDelegate, enableFeedback (no haptics in Qt Quick), the
//   announcement of the source's SemanticsService.tooltip (raw_tooltip.dart:579), the
//   inset of the keyboard (raw_tooltip.dart:822), TooltipTheme, TooltipVisibility,
//   animationStyle, the static dismissAllToolTips().
T.Popup {
    id: control

    // TooltipTriggerMode, in its order (raw_tooltip.dart:134-153)
    enum TriggerMode {
        Manual,
        LongPress,
        Tap
    }

    property string message
    property Item target: control.parent
    // tooltip.dart:429-431
    property int waitDuration: TooltipMotion.waitDuration
    property int showDuration: TooltipMotion.showDuration
    property int exitDuration: TooltipMotion.exitDuration
    property bool preferBelow: true // tooltip.dart:427
    property real verticalOffset: TooltipMotion.verticalOffset // tooltip.dart:426
    property int triggerMode: Tooltip.LongPress // tooltip.dart:433
    property bool excludeFromSemantics: false // tooltip.dart:432
    property bool enableTapToDismiss: true // tooltip.dart:155

    // The part, for measuring and tests
    readonly property Item labelItem: label

    signal triggered

    x: layout.place.x
    y: layout.place.y
    implicitWidth: Math.min(label.implicitWidth + control.leftPadding + control.rightPadding, layout.windowWidth)
    // ConstrainedBox(minHeight) around the padded line (tooltip.dart:582-584, 663-679)
    implicitHeight: Math.max(layout.minHeight, label.height + control.topPadding + control.bottomPadding)

    popupType: T.Popup.Item // docs/decisions/0010
    modal: false
    dim: false
    focus: false
    closePolicy: T.Popup.NoAutoClose
    // tooltip.dart:499-508
    leftPadding: layout.desktop ? 8 : 16
    rightPadding: layout.desktop ? 8 : 16
    topPadding: 4
    bottomPadding: 4
    // bodyMedium with the size of the platform (tooltip.dart:557-559, 572-574)
    font: layout.textStyle.font
    // FadeTransition (tooltip.dart:621-622)
    opacity: state.sprung ? Math.max(0, Math.min(1, state.fade.value)) : TooltipMotion.opacity(state.progress)

    // The sizes the platform chooses and the place
    QtObject {
        id: layout

        // TargetPlatform.macOS, linux and windows (tooltip.dart:493-496)
        readonly property bool desktop: control.Theme.platform === Theme.MacOS || control.Theme.platform === Theme.Linux || control.Theme.platform === Theme.Windows
        // _getDefaultTooltipHeight (tooltip.dart:492-497)
        readonly property real minHeight: layout.desktop ? 24 : 32
        // _getDefaultFontSize (tooltip.dart:510-515)
        readonly property real fontSize: layout.desktop ? 12 : 14
        // bodyMedium.copyWith(fontSize: ...) (tooltip.dart:557-559, 572-574): its line is the
        // multiple of the scaled size before it is rounded (painting/text_style.dart:
        // 1419-1420, decision 0026)
        readonly property textStyle textStyle: control.Theme.textTheme.bodyMedium.copyWith(layout.fontSize)

        // The overlay the source lays the tooltip out in: the window
        // (raw_tooltip.dart:821-831)
        readonly property real windowWidth: control.target ? control.target.Window.width : 0
        readonly property real windowHeight: control.target ? control.target.Window.height : 0

        // Counted up when the tooltip opens, so that the place is found again
        property int revision: 0

        // The top left corner in the coordinates of the parent
        readonly property point place: layout.placeFor(control.target, control.parent, layout.revision, control.target ? Qt.rect(control.target.x, control.target.y, control.target.width, control.target.height) : Qt.rect(0, 0, 0, 0), Qt.size(control.width, control.height), Qt.size(layout.windowWidth, layout.windowHeight), control.verticalOffset, control.preferBelow)

        // The arguments after the two items are what the place depends on
        function placeFor(target: Item, parent: Item, revision: int, box: rect, size: size, window: size, offset: real, below: bool): point {
            if (!target || !parent)
                return Qt.point(0, 0);
            // The center of the target in the window (raw_tooltip.dart:806-809)
            const center = target.mapToItem(null, box.width / 2, box.height / 2);
            const corner = TooltipMotion.position(window, size, center, offset, below);
            return parent.mapFromItem(null, corner.x, corner.y);
        }
    }

    // Where the tooltip is, the source's RawTooltipState. Written by its functions, the
    // transitions and the handlers only.
    QtObject {
        id: state

        // The animation's value (raw_tooltip.dart:543-557): 0 dismissed, 1 shown
        property real progress: 0
        // From aboutToHide() until the tooltip is hidden or shown again: the controller
        // runs in reverse
        property bool closing: false
        // Material 3 Expressive (docs/decisions/0032). The source's tooltip has no form of
        // that level. Compose's fades by the fast effects spring of the motion scheme and is
        // scaled from 0.8 by its fast spatial spring (compose material3: Tooltip.kt:214-233).
        // Here, when the tooltip's theme has that level at the moment it is shown or hidden,
        // its opacity is the fast effects spring's (fade), with the numbers of Springs for
        // Theme.motionScheme, from what is shown to 1 or 0 and kept between them, in the
        // place of the 150 ms and the 75 ms along the source's curve. One that is hidden
        // while it fades in, or shown again while it fades out, turns round with the velocity
        // it has. The time of a transition, which Qt wants when it begins, is the spring's:
        // opened() and closed() come when it rests. The scale is not ported: the source's
        // tooltip has its size at once, and nothing of it would move by that spring. The
        // spring is made when the tooltip first fades with that level (SpringParts); a
        // tooltip of Material 3 has none.
        property SpringMotion fade: null
        // whether the spring has the opacity at the moment
        property bool sprung: false
        // the milliseconds of the transition that began last
        property int springTime: 0

        // The tooltip is shown (to 1) or hidden (to 0)
        function aim(target: int) {
            // a way that began with a spring ends with it: Material 3 takes the tooltip at rest
            const onTheWay = state.sprung && state.fade.running;
            if (control.Theme.styleVariant !== Theme.Material3Expressive && !onTheWay) {
                if (state.sprung) {
                    const shown = Math.max(0, Math.min(1, state.fade.value));
                    state.fade.stop();
                    state.progress = shown;
                    state.sprung = false;
                }
                return;
            }
            if (state.fade === null)
                state.fade = SpringParts.motion.createObject(control) as SpringMotion;
            const fade = state.fade;
            if (!state.sprung) {
                // not the popup's opacity: Qt gives a popup that has closed the opacity 1
                // until the next step (Qt 6.11.3: qquickpopup.cpp, finalizeExitTransition())
                fade.value = TooltipMotion.opacity(state.progress);
                state.sprung = true;
            }
            // compose material3: Tooltip.kt:215
            fade.spring = Springs.spring(control.Theme.motionScheme, Springs.FastEffects);
            state.springTime = Math.max(1, fade.restTime(fade.value, target, fade.velocity));
            fade.animateTo(target);
        }
        // _activeHoveringPointerDevices is not empty (raw_tooltip.dart:562-567)
        property bool hovering: false
        // What the timer does when it is up, and the touchDelay of a show it delays
        // (raw_tooltip.dart:586-608)
        property bool timerShows: false
        property int timerTouchDelay: -1
        // The finger on the target: it moved beyond the slop, or its long press was
        // recognized (raw_tooltip.dart:643-650)
        property bool touchCanceled: false
        property bool longPressed: false
        // The touch ended while a press held back by a swipeable row went to the window again:
        // it begins again in the same turn, and is the same touch (touchActiveChanged below)
        property bool touchResumes: false

        readonly property bool dismissed: !control.visible
        readonly property bool forwardOrCompleted: control.visible && !state.closing

        function startTimer(duration: int, shows: bool, touchDelay: int) {
            state.timerShows = shows;
            state.timerTouchDelay = touchDelay;
            timerPause.duration = duration;
            timer.restart();
        }

        function timerUp() {
            if (state.timerShows)
                state.show(state.timerTouchDelay);
            else
                control.close();
        }

        // _scheduleShowTooltip (raw_tooltip.dart:586-608); a touchDelay below 0 is none
        function scheduleShow(withDelay: int, touchDelay: int) {
            if (state.dismissed && withDelay > 0)
                state.startTimer(withDelay, true, touchDelay);
            else
                state.show(touchDelay);
        }

        function show(touchDelay: int) {
            if (control.message === "")
                return;
            control.open();
            timer.stop();
            if (touchDelay >= 0)
                state.startTimer(touchDelay, false, -1);
        }

        // _scheduleDismissTooltip (raw_tooltip.dart:610-630)
        function scheduleDismiss(withDelay: int) {
            timer.stop();
            if (!state.forwardOrCompleted)
                return;
            if (withDelay > 0)
                state.startTimer(withDelay, false, -1);
            else
                control.close();
        }

        // _handleTapToDismiss (raw_tooltip.dart:688-694)
        function tapToDismiss() {
            if (!control.enableTapToDismiss)
                return;
            state.scheduleDismiss(0);
            state.hovering = false;
        }

        // _handleMouseEnter and _handleMouseExit (raw_tooltip.dart:738-769)
        function mouseEntered() {
            // the hover of a finger that is lifted (tooltipcoordinator.h)
            if (coordinator.touchWasLast())
                return;
            state.hovering = true;
            const othersDismissed = coordinator.dismissOthers();
            state.scheduleShow(othersDismissed ? 0 : control.waitDuration, -1);
        }

        function mouseLeft() {
            if (!state.hovering)
                return;
            state.hovering = false;
            state.scheduleDismiss(control.exitDuration);
        }

        // _handleGlobalPointerEvent (raw_tooltip.dart:666-684): a finger's press on the
        // target belongs to the long press or the tap
        function pressedAnywhere(scenePosition: point, mouse: bool) {
            if (!mouse && control.triggerMode !== Tooltip.Manual && state.onTarget(scenePosition))
                return;
            if (!timer.running && state.dismissed)
                return;
            state.tapToDismiss();
        }

        function onTarget(scenePosition: point): bool {
            const target = control.target;
            if (!target)
                return false;
            const local = target.mapFromItem(null, scenePosition.x, scenePosition.y);
            return target.contains(local);
        }

        // A finger or a stylus came down on the target, or was lifted
        function touchChanged(active: bool) {
            if (active) {
                state.touchCanceled = false;
                state.longPressed = false;
                if (control.triggerMode === Tooltip.LongPress)
                    longPress.restart();
                return;
            }
            longPress.stop();
            coordinator.claimedPoint = -1;
            if (state.touchCanceled)
                return;
            if (control.triggerMode === Tooltip.LongPress) {
                if (state.longPressed) {
                    // _handlePressUp (raw_tooltip.dart:722-727)
                    if (!state.hovering)
                        state.scheduleDismiss(control.showDuration);
                } else {
                    // lifted before the long press: onLongPressCancel
                    // (flutter 3.47.9: gestures/long_press.dart:663-668, 861-870)
                    state.tapToDismiss();
                }
            } else if (control.triggerMode === Tooltip.Tap) {
                if (coordinator.releaseTaken()) {
                    // another recognizer won the arena: onTapCancel (raw_tooltip.dart:657)
                    state.tapToDismiss();
                } else {
                    // _handleTap (raw_tooltip.dart:696-708)
                    control.triggered();
                    state.scheduleShow(0, state.hovering ? -1 : control.showDuration);
                }
            }
        }

        // The finger moved beyond the slop before its gesture was recognized
        // (flutter 3.47.9: gestures/recognizer.dart:721-737): the cancel of either
        // recognizer (raw_tooltip.dart:647, 657); the tap's slop holds after its accept too
        function touchMoved(distance: real) {
            if (state.touchCanceled || distance <= TooltipMotion.touchSlop)
                return;
            if (state.longPressed)
                return;
            state.touchCanceled = true;
            longPress.stop();
            state.tapToDismiss();
        }

        // The touch did not begin again after a press given again: it ended then
        function touchResumed() {
            if (!state.touchResumes)
                return;
            state.touchResumes = false;
            state.touchChanged(false);
        }

        // didExceedDeadline of the long press (flutter 3.47.9:
        // gestures/long_press.dart:641-647): _handleLongPress (raw_tooltip.dart:712-720)
        function longPressRecognized() {
            if (!control.watchers.touchActive || state.touchCanceled)
                return;
            state.longPressed = true;
            coordinator.claimedPoint = control.watchers.touchPoint;
            control.triggered();
            state.scheduleShow(0, -1);
        }

        // RawTooltip.dismissAllToolTips and the hover of another tooltip
        // (raw_tooltip.dart:484-495, 749-755)
        function dismissRequested() {
            state.scheduleDismiss(0);
        }
    }

    // The shared rules of all tooltips (tooltipcoordinator.h)
    TooltipCoordinator {
        id: coordinator

        target: control.target
        active: control.visible || timer.running || (control.watchers?.touchActive ?? false)
        shown: control.visible
        hovering: state.hovering
        onPressed: (scenePosition, mouse) => state.pressedAnywhere(scenePosition, mouse)
        onDismissRequested: state.dismissRequested()
    }

    // The source's single Timer (raw_tooltip.dart:541), here an animation, so that it
    // follows the clock of the scene
    SequentialAnimation {
        id: timer

        PauseAnimation {
            id: timerPause
        }
        ScriptAction {
            script: state.timerUp()
        }
    }

    // The deadline of the long press (flutter 3.47.9: gestures/long_press.dart:288)
    SequentialAnimation {
        id: longPress

        PauseAnimation {
            duration: TooltipMotion.longPressTimeout
        }
        ScriptAction {
            script: state.longPressRecognized()
        }
    }

    // What watches the pointers on the target: given by who makes the tooltip only when it
    // is needed (AttachedTooltip.qml), else the tooltip's own
    property TooltipWatchers watchers: null

    Component {
        id: ownWatchers

        TooltipWatchers {
            target: control.target
            message: control.message
            touches: control.triggerMode !== Tooltip.Manual
            describes: !control.excludeFromSemantics
        }
    }

    Connections {
        target: control.watchers

        function onMouseOverChanged() {
            if (control.watchers.mouseOver)
                state.mouseEntered();
            else
                state.mouseLeft();
        }

        // A swipeable row holds a finger's press back for 100 ms and then gives it to the window
        // again (SwipeArea): the touch on the target ends and begins again in that moment, as the
        // row takes the point's passive grabs first and the press gives them back. It is the same
        // touch, and the long press
        // keeps counting from the finger's press, as Android's view counts its long press from
        // the real press (android frameworks/base 1cdfff555f4a: core/java/android/view/
        // View.java:31499-31511)
        function onTouchActiveChanged() {
            const active = control.watchers.touchActive;
            if (coordinator.pressGivenAgain()) {
                if (!active) {
                    state.touchResumes = true;
                    Qt.callLater(state.touchResumed);
                    return;
                }
                if (state.touchResumes) {
                    state.touchResumes = false;
                    return;
                }
            }
            // a touch that begins outside that moment is a new one: the one that ended in it
            // is over, and the later check (touchResumed) must not end the new one
            if (active)
                state.touchResumes = false;
            state.touchChanged(active);
        }

        function onTouchDistanceChanged() {
            state.touchMoved(control.watchers.touchDistance);
        }

        function onTouchCanceled() {
            state.touchMoved(Number.POSITIVE_INFINITY);
        }

        // The tooltips are turned off (Theme.tooltips): one that is shown hides with its fade,
        // as the pointer that keeps it is watched no more, and a long press that is counting
        // shows nothing, also where the handler stays active for the finger it had
        function onWatchingChanged() {
            if (control.watchers.watching)
                return;
            longPress.stop();
            state.hovering = false;
            state.scheduleDismiss(0);
        }
    }

    // The popup's own item is nothing for assistive technology: Qt gives a popup the role of
    // a dialog, and iOS tells VoiceOver of a new screen when one appears. What is left is the
    // line of the message, as with the source, whose box has no semantics of its own
    // (tooltip.dart:659-679). The role is changed first: the item is told gone with the role
    // it has at that moment. What is told when the
    // tooltip is made is out of reach: its item is a dialog until this runs (Qt 6.11.3,
    // QQuickPopupPrivate::init()). That is once for a target, not at every showing.
    function hideFrame(): void {
        const frame = control.background?.parent ?? null;
        if (frame === null)
            return;
        frame.Accessible.role = Accessible.ToolTip;
        frame.Accessible.ignored = true;
    }

    // A tooltip that is made for a pointer on its target finds the pointer there already
    Component.onCompleted: {
        control.hideFrame();
        if (control.watchers === null) {
            control.watchers = ownWatchers.createObject(control) as TooltipWatchers;
            return;
        }
        if (control.watchers.touchActive)
            state.touchChanged(true);
        if (control.watchers.mouseOver)
            state.mouseEntered();
    }

    // The tooltip takes no pointer (ignorePointer: message != null, tooltip.dart:632-633):
    // the popup's own item is not found under the pointer, and what it holds takes none
    Binding {
        target: control.background ? control.background.parent : null
        property: "containmentMask"
        value: noPointer
    }

    NoPointer {
        id: noPointer
    }

    // The box and the line fade as one picture, as below the source's FadeTransition
    // (tooltip.dart:621-622): the popup's own item is drawn into a layer while it is
    // translucent
    Binding {
        target: control.background ? control.background.parent : null
        property: "layer.enabled"
        value: control.opacity < 1
    }

    // _TooltipBox (tooltip.dart:642-680): the line in the middle of the box (Center), as
    // wide as the message, at most the room in the window
    contentItem: Item {
        implicitWidth: label.implicitWidth
        implicitHeight: label.implicitHeight

        Label {
            id: label

            y: (parent.height - label.height) / 2
            width: Math.min(label.implicitWidth, parent.width)
            text: control.message
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            // TextAlign.start, by the layout and not by the letters. Qt turns the side round
            // itself where the text inherits the mirroring.
            horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
            // Colors.white in a light theme and Colors.black in a dark one
            // (tooltip.dart:557-558, 572-573; colors.dart:405, 304)
            color: control.Theme.dark ? "#ff000000" : "#ffffffff"
            // the line of the tooltip's style, not bodyMedium's: at 1.3 on the desktop the
            // font has 16 (15.6) and the line 22 (15.6 * 1.43); a size the app gives the
            // tooltip's font has the multiple of that size
            lineHeight: layout.textStyle.pixelLineHeightFor(label.font.pixelSize)
        }
    }

    // BoxDecoration (tooltip.dart:561-564, 576-579): Colors.white and Colors.grey[700]
    // (colors.dart:405, 2009) withOpacity(0.9), which rounds 229.5 to the alpha 230
    // (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:345-347)
    background: Rectangle {
        radius: 4
        color: control.Theme.dark ? "#e6ffffff" : "#e6616161"
    }

    // forward() from where the animation is, in the share of 150 ms that is left
    // (flutter 3.47.9: animation/animation_controller.dart:660-665)
    enter: Transition {
        NumberAnimation {
            target: state
            property: "progress"
            to: 1
            // with Material 3 Expressive the time of the spring, which has the opacity then
            duration: state.sprung ? state.springTime : TooltipMotion.fadeInDuration * (1 - state.progress)
        }
    }

    // reverse() in the share of 75 ms that is left
    exit: Transition {
        NumberAnimation {
            target: state
            property: "progress"
            to: 0
            duration: state.sprung ? state.springTime : TooltipMotion.fadeOutDuration * state.progress
        }
    }

    onAboutToShow: {
        state.aim(1);
        state.closing = false;
        // ensureTooltipVisible cancels the timer (raw_tooltip.dart:781-789); a show that
        // sets one does so after this
        timer.stop();
        ++layout.revision;
    }
    onAboutToHide: {
        state.aim(0);
        state.closing = true;
    }
    onClosed: {
        state.closing = false;
        if (state.sprung) {
            state.fade.value = 0;
            state.progress = 0;
            state.sprung = false;
        }
    }
}
