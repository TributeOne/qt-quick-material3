// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the list of the entries of its popup menu, the
// SingleChildScrollView with the ListBody of its _PopupMenu (popup_menu.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The inside of the style's Menu, its contentItem, and not an interface for apps: it may
// change with Menu.qml at any time.
//
// It lists the entries of the menu one below the other and scrolls when they do not fit
// (popup_menu.dart:784-787). It also is where an entry finds what it needs of its menu:
// MenuItem and MenuSeparator reach it as ListView.view and ask for their opacity during
// the opening and the closing, and MenuItem for its pointerMask while the menu closes.
ListView {
    id: root

    // The time of the menu's animation, 0..1 (MenuMotion.time())
    property real time: 1

    // The menu is closing: the list and its entries take no pointer any more, as the
    // source's route ignores pointers while it is popped (flutter: widgets/routes.dart:
    // 1157-1160, 1223-1225, read at 3.41.7). What the pointer does goes to what lies
    // below the menu. The entries stay enabled, so that they keep their colors while they
    // fade.
    property bool closing: false

    // What an entry and the list take as their containmentMask: while the menu closes, a
    // mask that contains no point, so that they are not found under the pointer
    // (Item.containmentMask). Qt has no way to make an item and all of its children
    // ignore the pointer other than enabled, which would change the entries' colors, so
    // each entry asks for it itself (MenuItem.qml).
    readonly property QtObject pointerMask: root.closing ? noPointer : null

    // The number of entries that are shown, and the widest implicit width among them. An
    // entry with visible: false is none of them (menuentrytracker.h).
    readonly property int entryCount: tracker.count
    readonly property real entryImplicitWidth: tracker.implicitWidth

    // The opacity of the entry that is the object index of the model: entry i of those
    // shown fades in over its own stretch of the time (MenuMotion.entryOpacity()).
    function entryOpacity(index: int): real {
        const shown = index >= 0 && index < tracker.indexes.length ? tracker.indexes[index] : -1;
        return MenuMotion.entryOpacity(root.time, shown, tracker.count);
    }

    // The padding above and below the entries scrolls with them: the source's
    // SingleChildScrollView puts it into its scrolled content (popup_menu.dart:784-787;
    // flutter 3.47.9: widgets/single_child_scroll_view.dart:250-252)
    topMargin: 8 // popup_menu_defaults_m3.g.dart:46
    bottomMargin: 8 // popup_menu_defaults_m3.g.dart:46
    implicitHeight: root.contentHeight + root.topMargin + root.bottomMargin

    // Scrolling only when the entries do not fit (the source's SingleChildScrollView)
    interactive: root.implicitHeight > root.height
    boundsBehavior: Flickable.StopAtBounds
    clip: true

    // The menu alone says which entry is the current one, and it alone handles the keys.
    // The list has no current item of its own: a list that follows the menu's index, as
    // Qt's styles bind it, is a second owner of it that moves its index by itself when
    // entries are inserted in front, which ended in a binding loop when a menu got
    // entries while it opened. Menu.qml brings the current entry into view instead.
    currentIndex: -1
    highlightFollowsCurrentItem: false
    keyNavigationEnabled: false

    MenuEntryTracker {
        id: tracker

        model: root.model as QtObject
    }

    // The list itself scrolls by presses and the wheel when its entries do not fit
    containmentMask: root.pointerMask

    QtObject {
        id: noPointer

        function contains(point: point): bool {
            return false;
        }
    }
}
