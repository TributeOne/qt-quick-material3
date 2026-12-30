// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MenuAnchor (menu_anchor.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A menu that opens from anything: the source's MenuAnchor. An extra type of this style
// (docs/decisions/0015).
//
//     MenuAnchor {
//         id: anchor
//
//         menu: Menu {
//             MenuItem { text: qsTr("Rename"); icon.name: "edit"; onTriggered: ... }
//             MenuItem { text: qsTr("Show hidden files"); checkable: true }
//
//             Menu {
//                 title: qsTr("Move to")
//
//                 MenuItem { text: qsTr("Archive") }
//             }
//         }
//
//         FilledButton {
//             text: qsTr("Edit")
//             onClicked: anchor.toggle()
//         }
//     }
//
// The children are what the menu belongs to, the source's builder and child, and the anchor is as
// large as they are. They say when the menu opens: open(), close() and toggle() are those of the
// source's MenuController, isOpen too. openAt() opens it with its upper left corner at a point of
// the anchor, for a menu at the place of a press (MenuController.open(position)). An anchor whose
// menu has no entry opens nothing, also where onAboutToShow would make them: that is not told then.
//
// The menu is a Menu whose entries are the source's MenuItemButton, CheckboxMenuButton,
// RadioMenuButton and SubmenuButton: what differs from a popup menu is in Menu.qml and
// MenuItem.qml. It lies below the anchor with their start edges on each other; without room below
// it goes above the anchor, and to the sides it is pushed in (MenuPanel.place()). alignmentOffset
// of the menu moves it. The menu's parent is the anchor from then on.
//
// A press beside the menu and its anchor closes it and reaches what lies there. With
// consumeOutsideTap, false by default, it is taken, and closes the menu when it is released; a
// press on the anchor closes it too then, and does not click what is in the anchor, which in the
// source is not beside the menu: there the press clicks it.
//
// Keys are the menu's: Down goes to its first entry, Escape closes it, and the focus is back where
// it was. The menu goes with the anchor when that moves or what it lies in scrolls; the source
// closes it then, and when the window changes its size. It does not go with an item that is moved by
// its transform, which nothing tells of.
//
// A menu that is taken from its anchor while it is open stays open and is a popup menu from then on;
// an app that wants it to go closes it before. In the source an open menu stays open too, and shows
// the new menuChildren (menu_anchor.dart:568-585).
//
// reservedPadding is that of the menu (Menu.qml). Not ported: animated, layerLink, childFocusNode,
// crossAxisUnconstrained, clipBehavior, useRootOverlay, semanticLabel, onAnimationStatusChanged and
// the style.
//
// For measuring and tests: the menu's background is the surface.
Item {
    id: control

    property Menu menu: null
    // Whether a press beside the open menu is taken (MenuAnchor.consumeOutsideTap)
    property bool consumeOutsideTap: false
    readonly property bool isOpen: control.menu !== null && control.menu.visible && !control.menu.closing

    // The menu that was given last, which is let go when another one comes
    property Menu heldMenu: null
    // It hears of fingers and keys only once it is there. An entry asks for it too, but may be made
    // as late as the menu opens
    readonly property PointerWatch input: PointerWatch

    // The menu begins to open and has closed (MenuAnchor.onOpen, onClose)
    signal opened
    signal closed

    function open(): void {
        control.show(false, 0, 0);
    }

    function openAt(x: real, y: real): void {
        control.show(true, x, y);
    }

    function close(): void {
        control.menu?.close();
    }

    function toggle(): void {
        if (control.isOpen)
            control.close();
        else
            control.open();
    }

    function show(atPoint: bool, x: real, y: real): void {
        const menu = control.menu;
        if (menu === null || menu.count === 0)
            return;
        // the source closes an open menu and opens it at the new place
        // (flutter 3.41.7: widgets/raw_menu_anchor.dart, _RawMenuAnchorState.open())
        menu.atPoint = atPoint;
        menu.openPoint = Qt.point(x, y);
        if (control.isOpen)
            return;
        menu.endClosing(control);
        // where the template puts it does not matter (Menu.qml, wayToPlace())
        menu.popup(control, 0, control.height);
    }

    function releaseMenu(): void {
        const former = control.heldMenu;
        if (former === null)
            return;
        control.heldMenu = null;
        former.aboutToShow.disconnect(control.opened);
        former.closed.disconnect(control.closed);
        // unless another anchor has taken it already
        if (former.anchorItem === control)
            former.leaveAnchor();
    }

    function takeMenu(): void {
        control.releaseMenu();
        control.heldMenu = control.menu;
        if (control.menu === null)
            return;
        control.menu.anchorItem = control;
        control.menu.ofAnchor = true;
        control.menu.parent = control;
        control.menu.barrier = Qt.binding(() => control.consumeOutsideTap);
        control.menu.aboutToShow.connect(control.opened);
        control.menu.closed.connect(control.closed);
    }

    implicitWidth: control.childrenRect.width
    implicitHeight: control.childrenRect.height

    onMenuChanged: control.takeMenu()
    // A menu that is not the anchor's child is still there later, and only that is worth the work
    Component.onDestruction: {
        if (control.heldMenu !== null)
            Qt.callLater(control.heldMenu.forgetAnchor);
    }
}
