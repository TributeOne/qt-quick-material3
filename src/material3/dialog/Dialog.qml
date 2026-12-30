// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Dialog (dialog.dart:48), the title and the
// paddings of its AlertDialog (dialog.dart:431) and the route of its showDialog
// (dialog.dart:1623, 1821), with the Material 3 defaults
// (generated/dialog_defaults_m3.g.dart). Lines of the Flutter framework
// (https://github.com/flutter/flutter) were read at 3.41.7, not at the pinned 3.47.9.
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A dialog: what the source shows with showDialog(), a surface in the middle of the window
// over a scrim.
//
//     Dialog {
//         id: dialog
//
//         title: qsTr("Rename")
//         standardButtons: Dialog.Cancel | Dialog.Ok
//
//         TextField { ... }
//     }
//
//     dialog.open()
//
// Written like this it looks like the source's AlertDialog with a title, a content and
// actions; AlertDialog adds the icon and a content that is a text.
//
// The surface (background, the part the reference calls container): the color
// surfaceContainerHigh, the corner radius 28, and neither a shadow nor a tint: the
// source's defaults give the elevation 6 a transparent shadow color and a transparent
// surface tint (dialog_defaults_m3.g.dart:14-15, 27, 30, 33).
//
// The place and the size, as showDialog() gives them:
// - in the middle of the window, whatever the dialog's parent is (dialog.dart:298,
//   dialog_defaults_m3.g.dart:13). An app that wants another place sets
//   anchors.centerIn (to its parent, or to undefined to use x and y).
// - at least 40 away from the left and the right edge of the window and 24 from the upper
//   and the lower one (dialog.dart:35, 270-272)
// - as wide as its widest part asks to be in one line, at least 280, and never wider than
//   the window allows (dialog.dart:277-278, 944). A text that wraps makes the dialog as
//   wide as it may be before it wraps.
// - as high as its parts, and not higher than the window allows; the content gets what
//   is left then (dialog.dart:935-941).
// An app that sets width or height has a dialog of that size.
// The window is the part of it inside its safe area: showDialog() puts a SafeArea around
// the dialog (dialog.dart:1849-1850), so the dialog is in the middle of that part and keeps
// its distances from that part's edges. The insets are the overlay's SafeArea.margins.
// With useSafeArea: false (showDialog's parameter) it is all of the window: the dialog is in its
// middle, and one that is large enough lies below a notch or the home indicator with its edges.
//
// The keyboard. While an on-screen keyboard covers the lower part of the window, the room
// ends at the keyboard's upper edge: the source adds the view insets to insetPadding
// (dialog.dart:270-272). The dialog then stands in the middle of the room above the
// keyboard, 24 from its edges, and is not higher than that room. It moves there, and back
// when the keyboard goes, within 100 ms along the curve decelerate, as the source's
// AnimatedPadding does with insetAnimationDuration and insetAnimationCurve
// (dialog.dart:86-87, 328-331); a dialog that opens while the keyboard is up stands above
// it from the start. The inset is ViewInsets.bottom. A dialog that an app places itself
// (anchors.centerIn to its parent, or x and y) keeps its place; only its height is
// limited by the room.
// The keyboard covers the safe area's lower inset, which counts no more then: the room ends
// at the higher of the two, as the source's SafeArea reads MediaQuery.padding, from which
// the engine takes the view insets.
// With useSafeArea: false the keyboard counts all the same, since the source has its inset in
// insetPadding and not in the SafeArea: the room goes from the window's upper edge to the
// keyboard, with nothing for a notch, and a keyboard lower than the home indicator's inset
// moves the dialog too.
//
// The parts, from top to bottom, with nothing between them (spacing is not used):
// - header: the title, DialogHeader. Hidden without a title.
// - the content, the children of the dialog: 24 to the left and the right, 16 above and
//   24 below (dialog.dart:873-879). The paddings are the control's and can be set. A
//   dialog without content, which is one whose content area has no child and no implicit
//   height, has no vertical padding, and its title has 20 below it (dialog.dart:845).
// - footer: a DialogButtonBox, which brings the paddings of the source's actions. Hidden
//   without a button. The buttons are its children, or standardButtons. In a dialog with
//   neither a title nor an icon nor content the buttons have 24 above them
//   (dialog.dart:900-906); an app's own header counts as something above them.
// An app's own header or footer (a RowLayout of buttons, say) is placed as with every
// style of Qt: at the upper or the lower edge, as wide as the dialog. It gets no padding
// from the style and brings its own, where the source has 24 to the left, to the right
// and below the actions.
//
// The barrier. The dialog is modal, as a route of the source is: nothing below it gets a
// press or a release or is hovered. The scrim is barrierColor, by default the color
// scheme's scrim at 32 % (dialog_defaults_m3.g.dart:36, dialog.dart:1656-1662); it belongs to the dialog
// (Overlay.modal and Overlay.modeless are set on it), not to the window. With
// barrierDismissible, a press beside the dialog closes it when it is released
// (flutter: widgets/modal_barrier.dart:438), and so does Escape (flutter:
// widgets/routes.dart:981-984); without it neither does. Both are the dialog's
// closePolicy, which an app may set instead. Closing this way is rejected().
//
// While the dialog closes, its barrier and its surface take no pointer, as the source's
// route ignores pointers on its barrier and its content while it runs backwards (flutter:
// widgets/routes.dart:1223-1225, 2281-2284): a press, a release and the hover beside the
// dialog, and on its surface away from its controls, reach what lies below. A click on
// something else right after an action closed the dialog arrives. Neither the scrim
// (DialogBarrier) nor the popup's own item nor the buttons of a DialogButtonBox in the
// footer are found under the pointer then (Item.containmentMask); a second click on the
// button that closed the dialog presses it no second time. The dialog stays modal, so
// that the scrim goes on fading.
//
// Opening and closing: the dialog fades within 150 ms, with the curve easeOut on the way
// in and on the way out (dialog.dart:1857, 1869-1870, 1883-1886); nothing is scaled
// (dialog.dart:1371-1378). The scrim fades for itself, in the same time, with the curve
// ease (flutter: widgets/routes.dart:1872, 2303-2313). The dialog fades as one picture, the
// surface with all that is on it, as below the source's FadeTransition: while it is translucent
// it is drawn into a layer, and at no other time. What an app's content or background draws
// outside of the dialog, a shadow for example, is not in that picture and appears at its end;
// the style's surface has none.
//
// Keys and focus are the template's: the open dialog has the focus (the source's route
// takes it, flutter: widgets/routes.dart:1140), Tab and Shift+Tab move through what is in
// the dialog and stay in it, Space presses the button that has the focus, and when the
// dialog closes the focus goes back to where it was. No button is the default one, and no
// button has the focus when the dialog opens, also when it opens again after a button had
// it: the source's route gives the focus to its own scope (flutter 3.47.9:
// widgets/routes.dart:1136-1138), where Qt gives it to the first button with the accept
// role (see DialogButtonBox.qml). An item of the app's in the content that has
// focus: true has the focus when the dialog opens.
// On iOS an app whose dialog closes with the keyboard up calls InputMethod.hide() before
// close(): Qt takes the focus from the field first, before aboutToHide() (Qt 6.11.3:
// qquickpopup.cpp, prepareExitTransition()), so the dialog cannot do it, and the keyboard
// goes later then.
//
// For assistive technology the dialog has the role Dialog and its title as its name, as
// Qt gives them (dialog.dart:862-868); the line of the title is no element of its own, so
// it is not read twice. The content and the buttons are elements of their own.
//
// The paddings to the sides of the icon, the title and the content, and those above the first
// of them, shrink with Theme.textScale, to a third of their value at a text scale of 2 and
// above: paddingScale, the source's paddingScaleFactor (dialog.dart:798-804, 1896-1901), as
// the source has it at dialog.dart:827-833, 850-858 and 881-889. The paddings between the
// parts and those of the actions stay.
//
// For measuring and tests, read-only: background is the surface, titleItem the lines of
// the title (null without a title) and paddingScale. The buttons are footer.itemAt(i).
//
// Known deviations from the source:
// - A dialog that is closed while it opens, or opened while it closes, begins its fade
//   anew; the source's goes back from where it is (flutter: widgets/routes.dart:148).
// - While the dialog closes, what an app puts into it, its content and an own header or
//   footer that is no DialogButtonBox, still takes presses, and the wheel does not reach
//   what lies below; the source's route ignores both (flutter: widgets/routes.dart:
//   1223-1225, 2281-2284). Qt has no way to make the children of an item ignore the
//   pointer other than enabled, which would change their looks, and a modal popup keeps
//   the wheel from what is below whatever its barrier contains (Qt 6.11.3, found by
//   test). Not modal, the dialog would lose its scrim's fade: Qt puts a new barrier in
//   its place then. The buttons of a DialogButtonBox take no pointer then.
// - A press on the barrier of a dialog that is not dismissible does nothing; the source
//   plays the system's alert sound (flutter: widgets/modal_barrier.dart:225-234).
// - The barrier is nothing for assistive technology; the source's is a button named
//   "Dismiss" on some platforms (dialog.dart:1856), and its dialog has the name "Alert"
//   on others (dialog.dart:791-797). These texts are not added yet (docs/decisions/0018).
// - The dialog's element has no description, and an app names it only through title:
//   it is an item of Qt's own popup, which a style cannot reach, and Accessible set on a
//   dialog does nothing ("Accessible attached property must be attached to an object
//   deriving from Item or Action"). The content is read as an element of its own.
// - Before open(), a button of the footer that the app hides counts for the implicit
//   size and the overflow of the buttons: every item of a closed popup is hidden, and Qt
//   offers no public way to read an item's own visible flag below a hidden parent. An
//   app that reads implicitWidth or implicitHeight before open() and hides buttons gets
//   other values than while the dialog is open.
// - The dialog is moved out of the middle of the window, for the keyboard and the safe
//   area, by drawing it there, a translation of the popup's item, since Qt centers a popup
//   only in the whole window or in its parent: its x and y and its place for Qt stay
//   those of the middle of the window. The keyboard's inset is taken from
//   Qt's report of the keyboard's height (see ViewInsets), which comes in one step: the
//   dialog moves in its own 100 ms, whatever the keyboard takes. The source gets the inset
//   frame by frame, and its dialog follows a few frames behind, since each value begins
//   the 100 ms anew from where the dialog is (flutter 3.47.9: widgets/
//   implicit_animations.dart:387-407). With an app that gives ViewInsets.bottom frame by
//   frame the dialog does the same here, at most a frame apart.
// - Not ported: elevation, shadowColor, surfaceTintColor, backgroundColor, shape, alignment,
//   insetPadding, constraints, clipBehavior, the fullscreen dialog, the adaptive
//   constructors, scrollable.
T.Dialog {
    id: control

    // Whether a press beside the dialog, when it is released, and Escape close it:
    // showDialog's barrierDismissible (dialog.dart:1626)
    property bool barrierDismissible: true

    // Whether the dialog keeps out of the safe area's insets: showDialog's useSafeArea
    // (dialog.dart:1629, 1849-1850). An on-screen keyboard counts either way.
    property bool useSafeArea: true

    // The color of the scrim: showDialog's barrierColor, by default the color scheme's
    // scrim at 32 % (dialog.dart:1656-1662, dialog_defaults_m3.g.dart:36)
    property color barrierColor: Qt.rgba(control.Theme.colorScheme.scrim.r, control.Theme.colorScheme.scrim.g, control.Theme.colorScheme.scrim.b, 0.32)

    // The style of the title (dialog_defaults_m3.g.dart:39): it gives the font and the height of
    // the lines, the color stays onSurface. An app assigns another one of the text theme.
    property textStyle titleTextStyle: control.Theme.textTheme.headlineSmall

    // The part, for measuring and tests
    readonly property Item titleItem: (control.header as DialogHeader)?.titleItem ?? null

    // _scalePadding (dialog.dart:1896-1901) of the text scale at the font size 14
    // (dialog.dart:798-804; titleLarge's size at :1281-1289 gives the same with a linear
    // scaler): lerpDouble(1, 1 / 3, clamp(scale, 1, 2) - 1)
    readonly property real paddingScale: 1 + (1 / 3 - 1) * (Math.min(Math.max(control.Theme.textScale, 1), 2) - 1)

    // A button of the style's footer that had the focus when the dialog closed keeps it
    // within the box's scope, and would have it again when the dialog opens: the focus
    // goes back to the dialog (see above)
    function dropFooterFocus() {
        const box = control.footer as DialogButtonBox;
        if (box && box.contentItem)
            box.contentItem.focus = false;
    }

    // The footer, the style's or an app's, is put after the content among the children
    // of the popup's item, so that assistive technology reads it after the content and
    // the Tab key reaches it after the content, as the source orders the actions last
    // (dialog.dart:936-941). Qt reads the children in their order, in which it puts header
    // and footer first, and neither z nor anything else of QML changes it. The background
    // stays the last child, where Qt puts it: it is neither read nor focused, and Qt
    // Quick only finds an app's item in it that reaches beyond the dialog while it is the
    // last child (see dialogorder.h).
    function orderFooter() {
        DialogOrder.stackLast(control.footer);
        DialogOrder.stackLast(control.background);
    }

    // IntrinsicWidth around the column (dialog.dart:944-950) in the constraints
    // minWidth: 280 (dialog.dart:277-278), which give way to the room the window leaves
    // inside insetPadding, 40 to the left and the right and 24 above and below
    // (dialog.dart:35, 270-272) and inside the safe area (dialog.dart:1849-1850). Without a
    // window there is no limit.
    //
    // Qt counts a header and a footer only while they are visible, which they are not in
    // a closed dialog. The style's DialogHeader and DialogButtonBox give their implicit
    // sizes themselves, 0 when they have nothing to show, so that a closed dialog asks for
    // the size of the open one; an app's own header or footer counts as Qt counts it.
    implicitWidth: Math.min(T.Overlay.overlay ? Math.max(0, T.Overlay.overlay.width - 80 - room.left - room.right) : Infinity, Math.max(280, (control.header as DialogHeader)?.implicitWidth ?? control.implicitHeaderWidth, control.implicitContentWidth + control.leftPadding + control.rightPadding, (control.footer as DialogButtonBox)?.implicitWidth ?? control.implicitFooterWidth))
    // The style's footer gives its height at the dialog's width (DialogButtonBox): Qt
    // gives the footer that width only after the content, and a height that changes then
    // would come back into this binding while it is written, a binding loop. An app's
    // footer gives its implicit height.
    // The safe area and the keyboard's inset make the room lower (dialog.dart:270-272,
    // 1849-1850).
    implicitHeight: Math.min(T.Overlay.overlay ? Math.max(0, T.Overlay.overlay.height - 48 - room.top - room.bottom) : Infinity, ((control.header as DialogHeader)?.implicitHeight ?? control.implicitHeaderHeight) + control.implicitContentHeight + control.topPadding + control.bottomPadding + ((control.footer as DialogButtonBox)?.implicitHeightAt(control.width) ?? control.implicitFooterHeight))

    // alignment (dialog_defaults_m3.g.dart:13, dialog.dart:298)
    anchors.centerIn: T.Overlay.overlay

    // The dialog goes above the keyboard by itself, so the keyboard covers nothing of what
    // is in it, also while it is still on the way (keyboardroom.h)
    KeyboardRoom.made: room.centered

    // What the dialog's children inherit: the content's text style, bodyMedium
    // (dialog_defaults_m3.g.dart:42, dialog.dart:891-892), also in a window that is not
    // the style's ApplicationWindow
    font: control.Theme.textTheme.bodyMedium.font

    popupType: T.Popup.Item // docs/decisions/0010
    modal: true
    focus: true
    closePolicy: control.barrierDismissible ? T.Popup.CloseOnEscape | T.Popup.CloseOnReleaseOutside : T.Popup.NoAutoClose

    // contentPadding (dialog.dart:873-879), the sides scaled, and the top where neither a
    // title nor an icon is above it (dialog.dart:881-889)
    leftPadding: 24 * control.paddingScale
    rightPadding: 24 * control.paddingScale
    topPadding: control.contentChildren.length > 0 || control.implicitContentHeight > 0 ? (((control.header as DialogHeader)?.shown ?? false) ? 16 : 16 * control.paddingScale) : 0
    bottomPadding: control.contentChildren.length > 0 || control.implicitContentHeight > 0 ? 24 : 0

    // dialog.dart:1857, 1869, 1883-1886; easeOut is Cubic(0.0, 0.0, 0.58, 1.0) (flutter:
    // animation/curves.dart:1623)
    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: 150
            easing.type: Easing.BezierSpline
            easing.bezierCurve: [0.0, 0.0, 0.58, 1.0, 1, 1]
        }
    }

    // The same time (flutter: widgets/routes.dart:148) and the same curve
    // (dialog.dart:1870), which the source applies to a value that runs from 1 to 0
    // (flutter: animation/animations.dart:432-436): the opacity is easeOut(1 - t). An
    // animation from 1 to 0 with the easing e shows 1 - e(t), so e is easeOut turned
    // about its middle, Cubic(1 - 0.58, 1 - 1.0, 1 - 0.0, 1 - 0.0).
    exit: Transition {
        NumberAnimation {
            property: "opacity"
            from: 1
            to: 0
            duration: 150
            easing.type: Easing.BezierSpline
            easing.bezierCurve: [0.42, 0.0, 1.0, 1.0, 1, 1]
        }
    }

    // Whether the dialog closes: from aboutToHide() until it is hidden or shown again.
    // Written by the popup's signals, not by the transitions, so that a dialog with an
    // app's own transitions, or none, does not stay closing.
    QtObject {
        id: motion

        property bool closing: false
    }

    // The keyboard's inset as the dialog follows it: ViewInsets.bottom in an
    // AnimatedPadding of insetAnimationDuration, 100 ms, and insetAnimationCurve,
    // Curves.decelerate (dialog.dart:86-87, 328-331), which is 1 - (1 - t)^2 (flutter
    // 3.47.9: animation/curves.dart:1266-1272, 1486). A new value begins the 100 ms anew from
    // where the inset is. The room above the keyboard is what room has of the window.
    //
    // The time is that of a clock that runs on while the values come. A Behavior would
    // start its animation anew with each: where an animation of the app gives a new value in
    // every frame, it never gets beyond its first moment and the dialog stands still until
    // the values end (Qt 6.11.3, found by test).
    QtObject {
        id: keyboard

        readonly property real target: ViewInsets.bottom
        property real inset: 0
        // where the inset was at the last new value, and when that came
        property real from: 0
        property real start: 0
        // the clock's milliseconds, in the time of the animations
        property real now: 0

        readonly property NumberAnimation clock: NumberAnimation {
            target: keyboard
            property: "now"
            from: 0
            to: 3600000
            duration: 3600000
        }

        onNowChanged: {
            const t = Math.max(0, Math.min(1, (keyboard.now - keyboard.start) / 100));
            keyboard.inset = keyboard.from + (keyboard.target - keyboard.from) * (1 - (1 - t) * (1 - t));
            if (t >= 1)
                keyboard.clock.stop();
        }
        onTargetChanged: {
            keyboard.from = keyboard.inset;
            if (!keyboard.clock.running) {
                keyboard.now = 0;
                keyboard.clock.start();
            }
            keyboard.start = keyboard.now;
        }
        // a dialog that is made while the keyboard is up has its inset from the start
        Component.onCompleted: {
            keyboard.clock.stop();
            keyboard.inset = keyboard.target;
        }
    }

    // What the window's edges lose to the safe area (dialog.dart:1849-1850) and to the
    // keyboard, which covers the lower inset of the safe area. The dialog is centered in
    // what is left (alignment center, dialog_defaults_m3.g.dart:13): moved from the middle
    // of the window, where Qt puts it, by half the difference of opposite edges.
    QtObject {
        id: room

        readonly property Item overlay: control.T.Overlay.overlay
        // whose insets count
        readonly property Item safe: control.useSafeArea ? room.overlay : null
        readonly property real left: room.safe ? room.safe.SafeArea.margins.left : 0
        readonly property real top: room.safe ? room.safe.SafeArea.margins.top : 0
        readonly property real right: room.safe ? room.safe.SafeArea.margins.right : 0
        readonly property real bottom: Math.max(room.safe ? room.safe.SafeArea.margins.bottom : 0, keyboard.inset)
        readonly property bool centered: control.anchors.centerIn === room.overlay
        readonly property Translate shift: Translate {
            x: room.x - picture.offset.x
            y: room.y - picture.offset.y
        }
        readonly property real x: room.centered ? (room.left - room.right) / 2 : 0
        readonly property real y: room.centered ? (room.top - room.bottom) / 2 : 0
    }

    // The layer of the fade. A dialog of an odd width in the middle of the window begins between
    // two pixels, and Qt draws a layer there over one pixel more than it has (Qt 6.11.3:
    // qquickshadereffectsource.cpp:741-746): the letters would be blurred, and jump when the fade
    // ends. So while there is a layer the item is moved back to a whole pixel of the screen, and
    // the picture is taken from as much further out (layer.sourceRect), in the size Qt draws it:
    // its pixels are those of the screen, and everything in it stays where it is.
    QtObject {
        id: picture

        readonly property Item item: control.background?.parent ?? null
        readonly property bool active: control.opacity < 1 && picture.item !== null
        // what the place of the item is beyond a whole pixel
        readonly property point offset: picture.active ? Qt.point(picture.beyond(picture.item.x + room.x), picture.beyond(picture.item.y + room.y)) : Qt.point(0, 0)
        readonly property rect source: picture.active ? Qt.rect(-picture.offset.x, -picture.offset.y, picture.drawn(picture.item.x, picture.item.width), picture.drawn(picture.item.y, picture.item.height)) : Qt.rect(0, 0, 0, 0)

        function beyond(place: real): real {
            const ratio = picture.item.Screen.devicePixelRatio;
            // a place that is a whole pixel but for the arithmetic is one
            return Math.max(0, place - Math.floor(place * ratio + 0.001) / ratio);
        }

        function drawn(place: real, length: real): real {
            return Math.ceil(place - Math.trunc(place)) + Math.ceil(length);
        }
    }

    Binding {
        target: picture.item
        property: "layer.sourceRect"
        value: picture.source
    }

    Binding {
        target: picture.item
        property: "layer.enabled"
        value: picture.active
    }

    NoPointer {
        id: noPointer
    }

    // isFirst (dialog.dart:900): the buttons of the style's footer, or of an app's
    // DialogButtonBox, have 24 above them where the dialog has neither an icon nor a title,
    // which the style's header shows, nor content (DialogButtonBox.qml). A header an app
    // makes itself is something above them; without any header nothing is.
    Binding {
        target: control.footer as DialogButtonBox
        property: "first"
        value: (control.header === null || (control.header as DialogHeader)?.shown === false) && control.contentChildren.length === 0 && control.implicitContentHeight <= 0
    }

    // The buttons of the style's footer, or of an app's DialogButtonBox, take no pointer
    // while the dialog closes (DialogButtonBox.qml)
    Binding {
        target: control.footer as DialogButtonBox
        property: "closing"
        value: motion.closing
    }

    // The popup's own item, the parent of the surface, takes presses on the whole
    // rectangle of the dialog; while the dialog closes it is not found under the pointer
    // (see above, and DialogBarrier.qml for the scrim)
    Binding {
        target: control.background ? control.background.parent : null
        property: "containmentMask"
        value: noPointer
        when: motion.closing
        restoreMode: Binding.RestoreBindingOrValue
    }

    // The popup's own item carries the surface and everything in it
    Binding {
        target: control.background ? control.background.parent : null
        property: "transform"
        value: room.shift
    }

    onAboutToShow: {
        motion.closing = false;
        control.orderFooter();
        control.dropFooterFocus();
    }
    onAboutToHide: motion.closing = true
    onOpened: motion.closing = false
    onClosed: motion.closing = false

    background: Rectangle {
        radius: 28 // dialog_defaults_m3.g.dart:15
        color: control.Theme.colorScheme.surfaceContainerHigh // dialog_defaults_m3.g.dart:27
    }

    header: DialogHeader {
        dialog: control
        titleStyle: control.titleTextStyle
        paddingScale: control.paddingScale
    }

    footer: DialogButtonBox {
        visible: count > 0
    }

    T.Overlay.modal: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
    }

    T.Overlay.modeless: DialogBarrier {
        dialog: control
        barrierColor: control.barrierColor
    }
}
