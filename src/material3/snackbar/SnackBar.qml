// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SnackBar (snack_bar.dart:295) and its
// SnackBarAction (snack_bar.dart:91) with the Material 3 defaults
// (generated/snackbar_defaults_m3.g.dart), and what its ScaffoldMessenger and its Scaffold
// (scaffold.dart) do with one snack bar.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: which springs of the motion scheme bring a snack bar in and
// out, from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/SnackbarHost.kt). Copyright 2021 The Android Open
// Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A short message at the bottom edge of the item it is declared in, with an optional
// action and an optional close icon: the source's SnackBar.
//
//     Item {
//         id: page
//
//         SnackBar {
//             id: snackBar
//
//             content: qsTr("Playlist removed")
//             actionLabel: qsTr("Undo")
//             onActionPressed: page.undo()
//         }
//     }
//
//     snackBar.open()
//
// From Qt: open() shows the bar and close() hides it, each with its animation; opened()
// and closed() say when. The bar is a popup of its window that is not modal: it takes no
// focus, closes by nothing beside it, and what lies beside it is used as before.
//
// Place. The item the bar is declared in (its parent) stands for the source's Scaffold:
// the bar lies on that item's bottom edge and is as wide as it. behavior chooses between
// SnackBar.Fixed, a bar from edge to edge, and SnackBar.Floating, a bar with rounded
// corners that keeps the distances of margin to the edges. The bar is as high as its
// content: 48 with one line of text, more when the text wraps.
//
// The safe area. The insets are the SafeArea.margins of the bar's parent, so they count as
// far as the parent reaches into them, and a parent that ends above them has none. The
// color of a fixed bar reaches the edges and its content keeps out of the insets at the
// left, the right and the bottom (snack_bar.dart:811-813); a floating bar is above the
// inset at the bottom as a whole, with its margin (scaffold.dart:1345-1356), and inside
// those at the left and the right (snack_bar.dart:846).
//
// Properties, with the source's names:
// - content: the message. Plain text; the source's content is any widget, typically a Text.
// - actionLabel: the label of the action; without one there is no action. actionPressed()
//   is the source's SnackBarAction.onPressed: emitted once per showing, after which the
//   action is disabled and the bar hides (snack_bar.dart:148-157).
// - showCloseIcon: a close icon at the end, which hides the bar (snack_bar.dart:720-731).
// - duration: how long the bar stays, in milliseconds, counted from the end of the
//   entrance (scaffold.dart:675-677). persist: the bar stays until it is closed. Bound to
//   "has an action", the source's default (snack_bar.dart:323, scaffold.dart:680-682).
//   Whether the bar persists is asked when the time is up; nothing hides it later.
// - paused: holds the clock of duration while it is true, for a bar that stays while the pointer
//   is over it, say; the rest of the time runs on afterwards. The clock begins at the end of the
//   entrance, also when it is paused then. The source has nothing like it.
// - backgroundColor, closeIconColor, elevation, margin: bound to the defaults; an app
//   overrides by assigning. margin holds for the floating bar only.
//
// Layout (snack_bar.dart:707-809): the text begins 24 from the start of a fixed bar and 16
// from that of a floating one, and has 14 above and below. Without action and close icon
// it ends as far from the end. The action follows with half of that distance on each side,
// the close icon with a twelfth on each side. When the label of the action, half of the
// start distance and 24 for the close icon together are more than a quarter of the
// parent's width less margin.left and margin.right, the action and the close icon get a
// line of their own below the text (snack_bar.dart:733-761, 798-806). The rule is the
// source's as it stands: the margin is subtracted for a fixed bar too, and the padding of
// the action's button is not counted.
//
// Entrance and exit (SnackBarMotion): 250 ms each. The fixed bar rises from the parent's
// bottom edge and sinks back; the floating bar is uncovered from below while it fades in
// between 100 and 150 ms, and fades out in its place.
//
// The shadow is that of the elevation, but the bar with its animation is clipped to the
// box the source lays it out in (ClipRect, snack_bar.dart:901): nothing of a fixed bar's
// shadow is seen, and the shadow of a floating bar ends at the distances of margin, so 10
// below the bar by default.
//
// Keyboard: opening takes no focus; an item that had it keeps it and its typing. Qt does not
// put the buttons of a popup that is not modal and takes no focus into the window's Tab
// order, so Tab from the window's content does not reach them; they get the focus from a
// click or from the app. In the bar Tab goes from the action to the close icon, Tab on the
// last button leaves to the item after the one that had the focus before, Backtab on the
// first goes back to that item, and a bar that leaves while one of its buttons has the
// focus gives the focus back to it.
//
// Assistive technology: the message is a static text and is announced politely when the
// bar begins to open, in place of the source's live region (snack_bar.dart:849-851). The
// action and the close icon are buttons in the accessibility tree while the bar is open,
// whose press action is a click. The action has its label as its name. The close icon has
// none: an app that shows it names its button (the IconButton that closeIconItem lies
// in) by its text or Accessible.name.
//
// Theme: as every popup of Qt Quick Controls with its own attached properties, the bar
// follows the Theme of its window, not that of its parent item; set Theme on the window
// or on the bar.
//
// Parts, read-only, for measuring and tests: background is the container, where it is at
// the moment (the fixed bar that enters has its top above the parent's bottom edge and
// the rest below it); labelItem is the lines of the message, as wide as the room it has;
// actionItem the painted box of the action, not its tap target; closeIconItem the square
// of the close icon. actionItem and closeIconItem are null without action or close icon.
// actionButton is the button of the action itself, for a name or a tooltip of the app's own, and
// null without an action.
//
// Known deviations from the source:
// - Two bars of one parent that are open lie over each other: a page that shows messages one
//   after the other, as the source's ScaffoldMessenger does, has a SnackBarMessenger.
// - The bar is in the overlay of its window, above the window's content and its other
//   popups in the order of opening; the source's is a part of the Scaffold, below dialogs
//   and menus.
// - The width in the rule for the action's own line is the parent's; the source takes the
//   window's (MediaQuery, snack_bar.dart:755).
// - The source's Scaffold keeps the bar above a bottom navigation bar and moves a floating
//   action button (scaffold.dart:1183-1361). Neither is here: an app chooses the parent.
// - The action and the close icon are not in the window's Tab order (see Keyboard).
// - The floating bar takes the presses of its margin, as the source's Dismissible does by
//   default (snack_bar.dart:859-863), also when an app sets margin, where the source
//   lets them through (deferToChild). What lies outside the box is reached as before.
// - Not ported: swiping the bar away (Dismissible, snack_bar.dart:855-868), the dismiss
//   action for assistive technology (snack_bar.dart:852-854), the tooltip and the name
//   "Close" of the close icon (snack_bar.dart:729; not added yet, docs/decisions/0018),
//   the bar without animation under accessibleNavigation (snack_bar.dart:872-873), the Hero (snack_bar.dart:898-900), width, padding, shape, hitTestBehavior,
//   dismissDirection, actionOverflowThreshold, onVisible (Qt's opened() is emitted at the
//   same moment), the colors of SnackBarAction, the themes, clipBehavior of the Material.
// - The popup's own paddings and insets are in use for the animation and are not for apps.
T.Popup {
    id: control

    // SnackBarBehavior (snack_bar_theme.dart:27-43)
    enum Behavior {
        Fixed,
        Floating
    }

    // What hid the bar by itself (hiddenBy)
    enum HiddenBy {
        Nothing,
        CloseIcon,
        Time
    }

    // The message
    property string content

    // snackbar_defaults_m3.g.dart:52
    property int behavior: SnackBar.Fixed

    // snackbar_defaults_m3.g.dart:58
    property bool showCloseIcon: false

    // _snackBarDisplayDuration (snack_bar.dart:31, 310)
    property int duration: SnackBarMotion.displayDuration

    // persist ?? action != null (snack_bar.dart:323)
    property bool persist: control.actionLabel !== ""

    // Whether the clock of duration is held
    property bool paused: false

    // SnackBarAction.label; empty: no action
    property string actionLabel

    // snackbar_defaults_m3.g.dart:18
    property color backgroundColor: control.Theme.colorScheme.inverseSurface

    // snackbar_defaults_m3.g.dart:61
    property color closeIconColor: control.Theme.colorScheme.onInverseSurface

    // snackbar_defaults_m3.g.dart:45
    property real elevation: 6

    // The distances of the floating bar to the edges of the parent: insetPadding
    // (snackbar_defaults_m3.g.dart:55). Set as margin.left, margin.top, margin.right,
    // margin.bottom.
    readonly property SnackBarMargin margin: SnackBarMargin {}

    // The parts, for measuring and tests
    readonly property Item labelItem: label
    readonly property Item actionItem: layout.hasAction ? action.background : null
    readonly property Item closeIconItem: control.showCloseIcon ? closeIcon.iconItem : null

    readonly property TextButton actionButton: layout.hasAction ? action : null

    // For SnackBarMessenger and not for apps: whether the close icon or the end of its time began
    // the last exit
    readonly property int hiddenBy: motion.hiddenBy

    // SnackBarAction.onPressed
    signal actionPressed

    // The bar lies on the bottom edge of its parent (scaffold.dart:1358-1361) as the box
    // of the source's Align: the share heightFactor of the full box (snack_bar.dart:883,
    // 892), a floating bar above the safe area's lower inset (scaffold.dart:1345-1356)
    x: 0
    y: (control.parent ? control.parent.height : 0) - control.height - (layout.floating ? layout.safeBottom : 0)
    width: control.parent ? control.parent.width : 0
    height: control.implicitHeight * motion.heightFactor
    implicitWidth: control.parent ? control.parent.width : 0
    implicitHeight: layout.boxHeight

    popupType: T.Popup.Item // docs/decisions/0010
    modal: false
    dim: false
    focus: false
    closePolicy: T.Popup.NoAutoClose
    // ClipRect (snack_bar.dart:901)
    clip: true
    padding: 0
    // The container keeps its size and its place in the full box, of which the popup is
    // the part at the bottom of the parent
    leftInset: layout.barX
    rightInset: control.width - layout.barX - layout.barWidth
    topInset: layout.barY
    bottomInset: control.height - layout.barY - layout.barHeight
    // FadeTransition (snack_bar.dart:878-879)
    opacity: motion.sprung ? (layout.floating ? Math.max(0, Math.min(1, motion.fade.value)) : 1) : SnackBarMotion.opacity(motion.progress, layout.floating)

    // Where the animation is. Written by the transitions and the action only.
    QtObject {
        id: motion

        // from 0 to 1 while the bar enters, back to 0 while it leaves
        property real progress: 0
        // the bar leaves, and began to when it had fully entered (SnackBarMotion)
        property bool reverseCurve: false
        // _haveTriggeredAction (snack_bar.dart:146)
        property bool actionTriggered: false
        // counts how often the bar was shown
        property int showings: 0
        property int hiddenBy: SnackBar.Nothing

        // Material 3 Expressive (docs/decisions/0032). The source's snack bar has no form of
        // that level. Compose's is scaled from 0.8 to 1 by the fast spatial spring of the
        // motion scheme and fades by its fast effects spring (compose material3:
        // SnackbarHost.kt:339-357, 401-420). Here, when the bar's theme has that level at
        // the moment it is shown or hidden, with the numbers of Springs for
        // Theme.motionScheme:
        // - the share of its height that the box of the bar has is the fast spatial spring's
        //   (size), from where it is to 1, and for the fixed bar that leaves to 0, in the
        //   place of the 250 ms along the source's curves. What moves stays the source's:
        //   the fixed bar rises, the floating one is uncovered, neither is scaled. The share
        //   is kept between 0 and 1, since the box is never higher than the bar: the
        //   expressive spring is not seen beyond its end.
        // - the opacity of the floating bar is the fast effects spring's (fade), between 0
        //   and 1, in the place of the source's interval of its time. The fixed bar does not
        //   fade, as in the source.
        // - the box of a floating bar that leaves keeps the height it has, the source's rule.
        // - a bar that is hidden while it enters, or shown again while it leaves, goes on
        //   from what is shown: the springs turn round with the velocity they have.
        // - the time of a transition, which Qt wants when it begins, is the springs':
        //   opened() comes when they rest, closed() when the floating bar has faded and
        //   when the fixed one is out of sight, which is before its spring rests.
        // The springs are made when the bar first moves with that level (SpringParts); a
        // bar of Material 3 has none.
        property SpringMotion size: null
        property SpringMotion fade: null
        // whether the springs have the bar at the moment
        property bool sprung: false
        // the milliseconds of the transition that began last
        property int springTime: 0

        readonly property real heightFactor: motion.sprung ? Math.max(0, Math.min(1, motion.size.value)) : SnackBarMotion.heightFactor(motion.progress, layout.floating, motion.reverseCurve)

        // The bar is shown (to 1) or hidden (to 0). With Material 3 Expressive the springs
        // take it from what is shown and the transition gets their time; with Material 3 the
        // progress has it again.
        function aim(target: int) {
            // a way that began with springs ends with them: Material 3 takes the bar at rest
            const onTheWay = motion.sprung && (motion.size.running || motion.fade.running);
            if (control.Theme.styleVariant !== Theme.Material3Expressive && !onTheWay) {
                if (motion.sprung) {
                    const shown = motion.heightFactor;
                    motion.size.stop();
                    motion.fade.stop();
                    motion.reverseCurve = false;
                    motion.progress = shown;
                    motion.sprung = false;
                }
                return;
            }
            if (motion.size === null) {
                motion.size = SpringParts.motion.createObject(control) as SpringMotion;
                motion.fade = SpringParts.motion.createObject(control) as SpringMotion;
            }
            const size = motion.size;
            const fade = motion.fade;
            if (!motion.sprung) {
                // not the popup's opacity: Qt gives a popup that has closed the opacity 1
                // until the next step (Qt 6.11.3: qquickpopup.cpp, finalizeExitTransition())
                const shown = SnackBarMotion.opacity(motion.progress, layout.floating);
                size.value = motion.heightFactor;
                fade.value = shown;
                motion.sprung = true;
            }
            // compose material3: SnackbarHost.kt:355, 342
            size.spring = Springs.spring(control.Theme.motionScheme, Springs.FastSpatial);
            fade.spring = Springs.spring(control.Theme.motionScheme, Springs.FastEffects);
            let time = 0;
            if (layout.floating) {
                time = fade.restTime(fade.value, target, fade.velocity);
                fade.animateTo(target);
            } else {
                fade.value = target;
            }
            if (target === 1) {
                time = Math.max(time, size.restTime(size.value, 1, size.velocity));
                size.animateTo(1);
            } else if (layout.floating) {
                // Threshold(0) (snack_bar.dart:605-609)
                size.stop();
            } else {
                // over when the bar is out of sight
                time = Math.min(size.restTime(size.value, 0, size.velocity), size.passTime(size.value, 0, size.velocity));
                size.animateTo(0);
            }
            motion.springTime = Math.max(1, time);
        }
    }

    // The layout of the source's build method (snack_bar.dart:706-809), in the
    // coordinates of the bar
    QtObject {
        id: layout

        readonly property bool floating: control.behavior === SnackBar.Floating
        readonly property bool hasAction: control.actionLabel !== ""
        readonly property bool hasCloseIcon: control.showCloseIcon

        // snack_bar.dart:707
        readonly property real horizontalPadding: layout.floating ? 16 : 24
        // snack_bar.dart:715-716
        readonly property real actionHorizontalMargin: layout.horizontalPadding / 2
        // snack_bar.dart:717-718
        readonly property real iconHorizontalMargin: layout.horizontalPadding / 12
        // _singleLineVerticalPadding (snack_bar.dart:29)
        readonly property real verticalPadding: 14

        // The safe area of the parent
        readonly property real safeLeft: control.parent ? control.parent.SafeArea.margins.left : 0
        readonly property real safeRight: control.parent ? control.parent.SafeArea.margins.right : 0
        readonly property real safeBottom: control.parent ? control.parent.SafeArea.margins.bottom : 0

        // The full box: the bar, and around a floating bar its margin
        // (snack_bar.dart:844) and the insets at its sides (snack_bar.dart:846)
        readonly property real barX: layout.floating ? layout.safeLeft + control.margin.left : 0
        readonly property real barWidth: Math.max(0, control.width - (layout.floating ? layout.safeLeft + control.margin.left + control.margin.right + layout.safeRight : 0))
        readonly property real boxHeight: layout.barHeight + (layout.floating ? control.margin.top + control.margin.bottom : 0)
        // The fixed bar is at the top of the box the popup is the upper part of
        // (AlignmentDirectional.topStart, snack_bar.dart:892), the floating bar at the
        // bottom of the box the popup is the lower part of (Alignment.bottomLeft,
        // snack_bar.dart:883)
        readonly property real barY: layout.floating ? control.height - layout.boxHeight + control.margin.top : 0

        // The rows of a fixed bar are inside the insets (snack_bar.dart:811-813): where
        // they begin, how wide they are and what is free below them
        readonly property real rowX: layout.floating ? 0 : layout.safeLeft
        readonly property real rowWidth: Math.max(0, layout.barWidth - (layout.floating ? 0 : layout.safeLeft + layout.safeRight))
        readonly property real rowsBottom: layout.floating ? 0 : layout.safeBottom

        // The sizes of the two buttons as the rows lay them out: their tap targets
        readonly property real actionWidth: layout.hasAction ? action.implicitWidth : 0
        readonly property real actionHeight: layout.hasAction ? action.implicitHeight : 0
        readonly property real closeIconWidth: layout.hasCloseIcon ? closeIcon.implicitWidth : 0
        readonly property real closeIconHeight: layout.hasCloseIcon ? closeIcon.implicitHeight : 0
        // maybeActionAndIcon with its paddings (snack_bar.dart:763-782)
        readonly property real trailingWidth: (layout.hasAction ? layout.actionWidth + 2 * layout.actionHorizontalMargin : 0) + (layout.hasCloseIcon ? layout.closeIconWidth + 2 * layout.iconHorizontalMargin : 0)
        readonly property real trailingHeight: Math.max(layout.actionHeight, layout.closeIconHeight)

        // actionAndIconWidth (snack_bar.dart:734-746): the label of the action in
        // labelLarge, the action's margin once, and the size of the icon; by the
        // precedence of ?? over + the icon's margin is never added (snack_bar.dart:746)
        readonly property real actionLabelWidth: action.labelItem ? action.labelItem.implicitWidth : 0
        readonly property real actionAndIconWidth: layout.actionLabelWidth + (layout.hasAction ? layout.actionHorizontalMargin : 0) + (layout.hasCloseIcon ? closeIcon.iconSize : 0)
        // snack_bar.dart:749-755: the margin also of a fixed bar. The parent's width
        // stands for the source's MediaQuery.widthOf.
        readonly property real snackBarWidth: control.width - (control.margin.left + control.margin.right)
        // actionOverflowThreshold (snackbar_defaults_m3.g.dart:64)
        readonly property real actionOverflowThreshold: 0.25
        // snack_bar.dart:761
        readonly property bool willOverflowAction: layout.actionAndIconWidth / layout.snackBarWidth > layout.actionOverflowThreshold

        // The first row: the content, Expanded, between the padding at the start
        // (snack_bar.dart:711) and either the action and the icon, or the padding at the
        // end (snack_bar.dart:712), or, with the action below, a box as wide as the
        // padding (snack_bar.dart:799)
        readonly property real contentEnd: layout.willOverflowAction || !(layout.hasAction || layout.hasCloseIcon) ? layout.horizontalPadding : layout.trailingWidth
        readonly property real contentWidth: Math.max(0, layout.rowWidth - layout.horizontalPadding - layout.contentEnd)
        // snack_bar.dart:791-796
        readonly property real contentHeight: layout.verticalPadding + label.implicitHeight + layout.verticalPadding
        // a Row is as high as its highest child and centers the others
        readonly property real firstRowHeight: layout.willOverflowAction ? layout.contentHeight : Math.max(layout.contentHeight, layout.trailingHeight)
        // The second row, with 14 below it (snack_bar.dart:802-806)
        readonly property real secondRowHeight: layout.willOverflowAction ? layout.trailingHeight + layout.verticalPadding : 0
        readonly property real barHeight: layout.firstRowHeight + layout.secondRowHeight + layout.rowsBottom

        // The row the action and the icon are in: its top and its height
        readonly property real trailingRowY: layout.willOverflowAction ? layout.firstRowHeight : 0
        readonly property real trailingRowHeight: layout.willOverflowAction ? layout.trailingHeight : layout.firstRowHeight
        // In the coordinates of the rows. Both end at the end of the bar: the padding has no end beside an action
        // or an icon (snack_bar.dart:712), and the second row is aligned to its end
        // (snack_bar.dart:805)
        readonly property real closeIconX: layout.rowWidth - layout.iconHorizontalMargin - layout.closeIconWidth
        readonly property real actionX: layout.rowWidth - (layout.hasCloseIcon ? layout.closeIconWidth + 2 * layout.iconHorizontalMargin : 0) - layout.actionHorizontalMargin - layout.actionWidth

        // x in the bar of something that is wide, in the direction of the layout
        function directed(x: real, wide: real): real {
            return layout.rowX + (control.mirrored ? layout.rowWidth - x - wide : x);
        }
    }

    // The keyboard. A popup that is not modal and takes no focus is not in the window's
    // Tab order (Qt 6.11.3): its buttons get the focus from a click or from the app, and
    // Qt then keeps Tab and Backtab between them. So that the focus does not stay caught
    // in the bar, Tab on its last button and Backtab on its first leave it, and a bar
    // that leaves with the focus gives it back: to the item that had it before the bar's
    // buttons got it, Tab to the item after that one.
    QtObject {
        id: keyboard

        // the window's item with the focus, outside of the bar, while the bar is shown
        property Item contentFocus: null

        // the window's item with the focus (the attached Window of the parent)
        function activeFocusItem(): Item {
            return control.parent ? control.parent.Window.activeFocusItem : null;
        }

        function inBar(item: Item): bool {
            const popupItem = control.background ? control.background.parent : null;
            for (let parent = item; parent; parent = parent.parent) {
                if (parent === popupItem)
                    return true;
            }
            return false;
        }

        // Whether an item contains the given one: the window's content item and the root
        // above it, through which the focus passes on its way into the bar
        function contains(item: Item, inner: Item): bool {
            for (let parent = inner; parent; parent = parent.parent) {
                if (parent === item)
                    return true;
            }
            return false;
        }

        function remember() {
            const item = keyboard.activeFocusItem();
            if (!item || keyboard.inBar(item))
                return;
            if (keyboard.contains(item, control.parent) || keyboard.contains(item, control.background ? control.background.parent : null))
                return;
            keyboard.contentFocus = item;
        }

        // Moves the focus out of the bar, forward or backward
        function leave(forward: bool) {
            let target = keyboard.contentFocus;
            if (target && forward)
                target = target.nextItemInFocusChain(true);
            if (!target && control.parent)
                target = control.parent.nextItemInFocusChain(forward);
            if (target && !keyboard.inBar(target))
                target.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason);
            else if (control.parent)
                control.parent.forceActiveFocus(Qt.OtherFocusReason);
        }

        // A bar that leaves while one of its buttons has the focus gives it back
        function giveBack() {
            const item = keyboard.activeFocusItem();
            if (!item || !keyboard.inBar(item))
                return;
            if (keyboard.contentFocus)
                keyboard.contentFocus.forceActiveFocus(Qt.OtherFocusReason);
            else
                keyboard.leave(true);
        }
    }

    Connections {
        target: control.visible && control.parent ? control.parent.Window : null

        function onActiveFocusItemChanged() {
            // the handler can still run while the bar is being destroyed
            if (keyboard)
                keyboard.remember();
        }
    }

    // The message stays: a Timer in the source (scaffold.dart:675-685), here an animation,
    // so that it follows the clock of the scene
    SequentialAnimation {
        id: displayTime

        PauseAnimation {
            duration: control.duration
        }
        ScriptAction {
            script: {
                // scaffold.dart:680-683
                if (!control.persist) {
                    motion.hiddenBy = SnackBar.Time;
                    control.close();
                }
            }
        }
    }

    contentItem: Item {
        Item {
            id: bar

            x: layout.barX
            y: layout.barY
            width: layout.barWidth
            height: layout.barHeight

            // contentTextStyle (snackbar_defaults_m3.g.dart:41-42): bodyMedium in
            // onInverseSurface
            Label {
                id: label

                x: layout.directed(layout.horizontalPadding, layout.contentWidth)
                y: (layout.firstRowHeight - layout.contentHeight) / 2 + layout.verticalPadding
                width: layout.contentWidth
                text: control.content
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                // TextAlign.start, by the layout and not by the letters. Qt turns the side round
                // itself where the text inherits the mirroring.
                horizontalAlignment: control.mirrored && !label.LayoutMirroring.enabled ? Text.AlignRight : Text.AlignLeft
                font: control.Theme.textTheme.bodyMedium.font
                lineHeight: control.Theme.textTheme.bodyMedium.pixelLineHeight
                color: control.Theme.colorScheme.onInverseSurface
            }

            // SnackBarAction: a TextButton (snack_bar.dart:208-215)
            TextButton {
                id: action

                x: layout.directed(layout.actionX, layout.actionWidth)
                y: layout.trailingRowY + (layout.trailingRowHeight - layout.actionHeight) / 2
                visible: layout.hasAction
                // onPressed: _haveTriggeredAction ? null : _handlePressed (snack_bar.dart:213)
                enabled: !motion.actionTriggered
                text: control.actionLabel
                // actionTextColor (snackbar_defaults_m3.g.dart:21-35), which the state
                // layer follows (styleFrom(overlayColor:), snack_bar.dart:209)
                foregroundColor: control.Theme.colorScheme.inversePrimary
                // disabledActionTextColor (snackbar_defaults_m3.g.dart:38)
                disabledForegroundColor: control.Theme.colorScheme.inversePrimary
                // no fill, nor once it was triggered: Colors.transparent for the disabled
                // state too (snack_bar.dart:198-202, 211), where a disabled TextButton of
                // Material 3 Expressive has a fill of its own
                disabledBackgroundColor: "#00000000"
                // padding: EdgeInsets.symmetric(horizontal: horizontalPadding)
                // (snack_bar.dart:771): nothing above and below, and the visual density
                // takes nothing off the sides (button_style_button.dart:529-533)
                leftPadding: layout.horizontalPadding
                rightPadding: layout.horizontalPadding
                topPadding: 0
                bottomPadding: 0
                onClicked: {
                    // _handlePressed (snack_bar.dart:148-157)
                    if (motion.actionTriggered)
                        return;
                    // the focus goes back before the action is disabled, which would
                    // leave it nowhere
                    keyboard.giveBack();
                    motion.actionTriggered = true;
                    const showing = motion.showings;
                    control.actionPressed();
                    // not a bar that the app has shown anew meanwhile
                    if (motion.showings === showing)
                        control.close();
                }
                Keys.onTabPressed: event => {
                    if (layout.hasCloseIcon)
                        closeIcon.forceActiveFocus(Qt.TabFocusReason);
                    else
                        keyboard.leave(true);
                    event.accepted = true;
                }
                Keys.onBacktabPressed: event => {
                    keyboard.leave(false);
                    event.accepted = true;
                }
            }

            // The close icon: an IconButton (snack_bar.dart:720-731)
            IconButton {
                id: closeIcon

                x: layout.directed(layout.closeIconX, layout.closeIconWidth)
                y: layout.trailingRowY + (layout.trailingRowHeight - layout.closeIconHeight) / 2
                visible: layout.hasCloseIcon
                icon.name: "close" // snack_bar.dart:723
                iconSize: 24 // snack_bar.dart:724
                color: control.closeIconColor // snack_bar.dart:725
                // snack_bar.dart:726-728
                onClicked: {
                    motion.hiddenBy = SnackBar.CloseIcon;
                    control.close();
                }
                Keys.onTabPressed: event => {
                    keyboard.leave(true);
                    event.accepted = true;
                }
                Keys.onBacktabPressed: event => {
                    if (layout.hasAction && action.enabled)
                        action.forceActiveFocus(Qt.BacktabFocusReason);
                    else
                        keyboard.leave(false);
                    event.accepted = true;
                }
            }
        }
    }

    // The Material (snack_bar.dart:823-827): the color without a tint (no
    // surfaceTintColor is given, elevation_overlay.dart:31-38), the shape of the floating
    // bar only (snack_bar.dart:818-819, snackbar_defaults_m3.g.dart:48-49)
    background: Rectangle {
        radius: layout.floating ? 4 : 0
        color: control.backgroundColor

        ElevationShadow {
            anchors.fill: parent
            z: -1
            radius: parent.radius
            elevation: control.elevation
            color: control.Theme.colorScheme.shadow // material.dart:460
        }
    }

    // The bar fades as one picture, shadow, container and content together, as below the
    // source's FadeTransition (snack_bar.dart:878-887): the popup's own item, which is
    // the parent of the container, is drawn into a layer while it is translucent.
    Binding {
        target: control.background.parent
        property: "layer.enabled"
        value: control.opacity < 1
    }

    // snack_bar.dart:30, 519-530: 250 ms, linear; with Material 3 Expressive the time of the
    // springs, which have the bar then
    enter: Transition {
        SequentialAnimation {
            ScriptAction {
                script: {
                    motion.reverseCurve = false;
                    // a bar that is shown again is a new one in the source
                    // (scaffold.dart:378-381)
                    motion.actionTriggered = false;
                }
            }
            NumberAnimation {
                target: motion
                property: "progress"
                from: 0
                to: 1
                duration: motion.sprung ? motion.springTime : SnackBarMotion.transitionDuration
            }
        }
    }

    // hideCurrentSnackBar (scaffold.dart:493): the controller runs back, in the share of
    // the time that the progress has of the whole way (flutter 3.41.7:
    // animation/animation_controller.dart:663-668)
    exit: Transition {
        SequentialAnimation {
            ScriptAction {
                script: motion.reverseCurve = motion.progress >= 1
            }
            NumberAnimation {
                target: motion
                property: "progress"
                to: 0
                duration: motion.sprung ? motion.springTime : SnackBarMotion.transitionDuration * motion.progress
            }
        }
    }

    onAboutToShow: {
        motion.aim(1);
        ++motion.showings;
        motion.hiddenBy = SnackBar.Nothing;
        keyboard.contentFocus = null;
        keyboard.remember();
        // liveRegion (snack_bar.dart:851)
        if (control.content !== "")
            label.Accessible.announce(control.content, Accessible.Polite);
    }
    // The time counts from the end of the entrance (scaffold.dart:675-677) and ends with
    // any hiding (scaffold.dart:500-501)
    onOpened: {
        displayTime.restart();
        if (control.paused && displayTime.running)
            displayTime.pause();
    }
    onPausedChanged: {
        if (!displayTime.running)
            return;
        if (control.paused)
            displayTime.pause();
        else
            displayTime.resume();
    }
    onAboutToHide: {
        motion.aim(0);
        displayTime.stop();
        keyboard.giveBack();
    }
    onClosed: {
        // the next entrance begins at nothing
        if (motion.sprung) {
            motion.size.value = 0;
            motion.fade.value = 0;
            motion.progress = 0;
            motion.sprung = false;
        }
    }
}
