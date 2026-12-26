// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its SimpleDialog (dialog.dart:1145).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A dialog that offers a choice between several rows: the source's SimpleDialog.
//
//     SimpleDialog {
//         id: dialog
//
//         title: qsTr("Sort by")
//
//         SimpleDialogOption { text: qsTr("Name"); onClicked: dialog.close() }
//         SimpleDialogOption { text: qsTr("Date"); onClicked: dialog.close() }
//     }
//
//     dialog.open()
//
// It is the style's Dialog, which says what the surface, the barrier, the place, the keyboard
// and the motion are, and differs in this:
// - The title is titleLarge (titleTextStyle, dialog.dart:1283-1284), with 24 to the left, above
//   and to the right and nothing below (dialog.dart:1152).
// - The children are the rows (rows), one below the other and each as wide as the dialog:
//   SimpleDialogOption, ListTile, RadioListTile or any other item. A Repeater may make them; a
//   model that only moves rows calls forceLayout() on the dialog afterwards.
// - Around the rows are 12 above and 16 below and nothing at the sides (dialog.dart:1155). They
//   scroll below the title, with these paddings, when the window is too low for them. The one
//   below, and the one above where there is no title, are times paddingScale
//   (dialog.dart:1319-1329), as are the title's to the sides and above (dialog.dart:1294-1302).
// - The width goes in steps of 56 (dialog.dart:1338-1339): that of the widest row or the title in one
//   line, rounded up, at least 280 and at most what the window leaves.
// - There are no actions. A footer or standardButtons still work as in Dialog.
//
// The dialog does not close by itself when a row is clicked, as in the source. While it closes
// the rows take no pointer, as everything in the source's route: a second tap is none.
//
// Keys: Tab goes through the rows, and so do the arrow keys up and down once a row has the
// focus, up to the first and the last one (the source's DirectionalFocusIntent, flutter 3.47.9:
// widgets/app.dart:1281-1282). What a row does with an arrow key itself comes first: in a group
// of RadioListTile it chooses the next one of the group, and a text field keeps it. A row that
// gets the focus by a key scrolls into view.
//
// flickable is what scrolls the rows, a plain Flickable, so that an app attaches a ScrollBar to
// it or gives it to a scroller of its own that sets interactive to false and writes contentY.
//
// For measuring and tests, read-only: background is the surface and titleItem the lines of the
// title.
//
// Known deviations from the source, beside those of Dialog: while no row has the focus the arrow
// keys do nothing, where the source goes to the first row (T.Popup has no Keys). On the desktop
// the source shows a scroll bar; here the app attaches one. Not ported: titlePadding,
// contentPadding, contentTextStyle (the dialog's font is what the rows inherit), semanticLabel.
Dialog {
    id: control

    // The rows, which are the dialog's children
    default property alias rows: list.data

    readonly property Flickable flickable: control.contentItem as Flickable

    // Places the rows now: for a model that moved one, which Qt does not tell (childlayout.h)
    function forceLayout(): void {
        list.forceLayout();
    }

    titleTextStyle: control.Theme.textTheme.titleLarge

    // contentPadding (dialog.dart:1155) is inside of what scrolls
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    // IntrinsicWidth with stepWidth around the title and the rows (dialog.dart:1338-1345)
    contentWidth: Math.ceil(Math.max(list.implicitWidth, (control.header as DialogHeader)?.implicitWidth ?? control.implicitHeaderWidth) / 56) * 56
    contentHeight: list.implicitHeight + inner.above + inner.below

    onAboutToShow: inner.closing = false
    onAboutToHide: inner.closing = true
    onOpened: inner.closing = false
    onClosed: inner.closing = false

    QtObject {
        id: inner

        // dialog.dart:1155, scaled below, and above without a title (dialog.dart:1323-1328)
        readonly property real above: control.title !== "" ? 12 : 12 * control.paddingScale
        readonly property real below: 16 * control.paddingScale

        // Whether the dialog closes, as Dialog.qml has it
        property bool closing: false

        // Whether an item is a row or in one
        function holds(item: Item): bool {
            for (let i = item; i !== null; i = i.parent) {
                if (i === list)
                    return true;
            }
            return false;
        }

        // What in an item takes the focus from a key, in the order of the rows. Not Qt's chain of
        // the Tab key (nextItemInFocusChain()): on a Mac with its default setting that leaves out
        // every button, and it goes round.
        function stopsIn(item: Item): list<Item> {
            let stops = [];
            for (const child of item.children) {
                if (!child.visible || !child.enabled)
                    continue;
                if (child.activeFocusOnTab)
                    stops.push(child);
                stops = stops.concat(inner.stopsIn(child));
            }
            return stops;
        }
    }

    NoPointer {
        id: noPointer
    }

    // The rows are not declared in the contentItem, which Qt makes after an app's rows. Until then
    // they are in the one a Dialog has at first, and so have the dialog's font from the begin on:
    // Qt does not tell the controls in an item that gets another parent.
    SimpleDialogRows {
        id: list

        y: inner.above
        width: control.flickable.width
        mask: inner.closing ? noPointer : null
    }

    contentItem: Flickable {
        id: flick

        readonly property bool overflows: flick.contentHeight > flick.height
        // The row with the focus, or a button in it
        readonly property T.AbstractButton focusedButton: {
            const button = flick.Window.activeFocusItem as T.AbstractButton;
            return button !== null && inner.holds(button) ? button : null;
        }

        // The arrow keys between the rows
        function step(forward: bool): bool {
            if (flick.focusedButton === null)
                return false;
            const stops = inner.stopsIn(list);
            const next = stops[stops.indexOf(flick.focusedButton) + (forward ? 1 : -1)];
            if (next === undefined)
                return false;
            next.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason);
            return true;
        }

        contentWidth: flick.width
        contentHeight: control.contentHeight
        // Only rows that scroll are cut off (flutter: widgets/single_child_scroll_view.dart)
        clip: flick.overflows
        // the room around the rows, see the mask of the list
        containmentMask: inner.closing ? noPointer : null
        flickableDirection: Flickable.AutoFlickIfNeeded
        // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere (flutter:
        // widgets/scroll_configuration.dart:243-257)
        boundsBehavior: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

        // Only what the row leaves
        Keys.onUpPressed: event => event.accepted = flick.step(false)
        Keys.onDownPressed: event => event.accepted = flick.step(true)

        // The source shows what gets the focus by a key (flutter: widgets/focus_traversal.dart,
        // requestFocusCallback)
        onFocusedButtonChanged: {
            const button = flick.focusedButton;
            if (button === null || !button.visualFocus)
                return;
            const top = button.mapToItem(flick.contentItem, 0, 0).y;
            flick.contentY = Reveal.offset(flick, top, top + button.height);
        }

        Component.onCompleted: list.parent = flick.contentItem
    }
}
