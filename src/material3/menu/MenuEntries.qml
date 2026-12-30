// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the list of the entries of its popup menu, the
// SingleChildScrollView with the ListBody of its _PopupMenu (popup_menu.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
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

    // Material 3 Expressive: whether the menu has it and has the vibrant colors, which its
    // entries ask here, and the groups of its entries (menuentrytracker.h)
    property bool expressive: false
    // Whether the menu has the 8 above and below the entries itself, in a panel of the source's
    // menu anchor, whose padding does not scroll
    property bool panel: false
    // Whether the menu has opened fully and is not closing
    property bool open: false
    property bool vibrant: false
    // Whether the menu has a contentItem of the app's own, and this list is only asked for what
    // its entries are
    property alias plain: tracker.plain
    // Whether the MenuGroups of the menu are set apart (Menu.grouped)
    property alias apart: tracker.apart
    readonly property alias groupTops: tracker.groupTops
    readonly property alias groupBottoms: tracker.groupBottoms
    // The title of the group the menu begins with, which is no entry (menugroups.h): it lies
    // above the first one, in the margin of the list. Null in a menu without a MenuGroup.
    property MenuGroupTitle title: null
    readonly property real titleRoom: root.title?.visible ? root.title.height : 0

    // Whether the menu is seen and scrolls: it gets its scroll bar then (MenuParts.scrollBar), one
    // whose entries fit has none. A list that is not shown is that of a native menu or of one with
    // a contentItem of the app's. A rounding of the heights, as while the menu grows, is no
    // scrolling. Compose's menus show no bar (MenuParts.qml).
    readonly property bool scrolls: root.visible && root.parent !== null && !root.closing && !root.expressive && root.implicitHeight - root.height > 0.001

    // The opacity of the entry that is the object index of the model: entry i of those
    // shown fades in over its own stretch of the time (MenuMotion.entryOpacity()).
    function entryOpacity(index: int): real {
        const shown = index >= 0 && index < tracker.indexes.length ? tracker.indexes[index] : -1;
        return MenuMotion.entryOpacity(root.time, shown, tracker.count);
    }

    // Puts the entries of the menu's MenuGroups among its own (menugroups.h)
    function takeGroups(menu: QtObject): void {
        if (!tracker.hasNewGroups(menu))
            return;
        tracker.takeGroups(menu, MenuParts.edge);
        root.makeTitle();
    }

    // The menu is shown: what is hidden can be told now (menuentrytracker.h)
    function look(): void {
        if (root.expressive)
            tracker.update();
    }

    function makeTitle(): void {
        if (root.title !== null || !root.expressive || root.plain || !tracker.grouped)
            return;
        const title = MenuParts.title.createObject(root.contentItem) as MenuGroupTitle;
        title.group = Qt.binding(() => tracker.leadingGroup);
        title.vibrant = Qt.binding(() => root.vibrant);
        title.visible = Qt.binding(() => root.expressive && title.implicitHeight > 0);
        title.width = Qt.binding(() => root.width);
        title.height = Qt.binding(() => title.implicitHeight);
        title.y = Qt.binding(() => root.originY - title.height);
        root.title = title;
    }

    // It lies beside the list, in the popup's own item: Qt's menu takes every item that comes to be a
    // child of its contentItem for an entry (Qt 6.11.3: qquickmenu.cpp, itemChildAdded())
    function makeScrollBar(): void {
        if (root.scrolls && root.T.ScrollBar.vertical === null)
            root.T.ScrollBar.vertical = MenuParts.scrollBar.createObject(root.parent, {
                entries: root
            }) as ScrollBar;
    }

    // Brings an entry into view, with the title of its group where it is the first of it
    function showEntry(index: int): void {
        root.positionViewAtIndex(index, ListView.Contain);
        if (!root.expressive)
            return;
        const lead = tracker.leadOf(index);
        if (lead === 0) {
            root.contentY = Math.min(root.contentY, root.originY - root.topMargin);
        } else if (lead < index) {
            root.positionViewAtIndex(lead, ListView.Contain);
            root.positionViewAtIndex(index, ListView.Contain);
        }
    }

    // The padding above and below the entries scrolls with them: the source's
    // SingleChildScrollView puts it into its scrolled content (popup_menu.dart:784-787;
    // flutter 3.47.9: widgets/single_child_scroll_view.dart:250-252)
    // With Material 3 Expressive it is that of a group (compose material3:
    // MenuDefaults.kt:886-887; Menu.kt:2378-2379): written when the level is, so that a menu of
    // Material 3 is bound to panel alone
    topMargin: root.panel ? 0 : 8 // popup_menu_defaults_m3.g.dart:46
    bottomMargin: root.panel ? 0 : 8 // popup_menu_defaults_m3.g.dart:46
    // A menu of Material 3 without an entry that is shown is these margins high; so is one of
    // Material 3 Expressive, whose own are 4 together: an open menu is seen.
    implicitHeight: root.expressive ? (tracker.groupTops.length > 0 ? tracker.length + root.topMargin + root.bottomMargin : 16) : root.contentHeight + root.topMargin + root.bottomMargin

    onExpressiveChanged: {
        tracker.expressive = root.expressive;
        root.makeTitle();
        root.topMargin = root.expressive ? Qt.binding(() => 2 + root.titleRoom) : Qt.binding(() => root.panel ? 0 : 8);
        root.bottomMargin = root.expressive ? 2 : Qt.binding(() => root.panel ? 0 : 8);
    }

    onScrollsChanged: root.makeScrollBar()

    // A list that does not scroll stays at its beginning
    onTopMarginChanged: {
        if (root.expressive && !root.interactive)
            root.contentY = root.originY - root.topMargin;
    }

    // Scrolling only when the entries do not fit (the source's SingleChildScrollView)
    interactive: root.implicitHeight > root.height
    // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
    acceptedButtons: Qt.NoButton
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

    NoPointer {
        id: noPointer
    }
}
