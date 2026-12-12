// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its PopupMenuButton without a child
// (popup_menu.dart), the place of its menu by the _PopupMenuRouteLayout (popup_menu.dart)
// and the adaptive icon Icons.adaptive.more (icons.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A button that opens a menu of its entries: the source's PopupMenuButton with the default
// icon button (popup_menu.dart:1825-1836). An extra type of this style
// (docs/decisions/0015).
//
//     PopupMenuButton {
//         tooltip: qsTr("Options of the playlist")
//
//         MenuItem { text: qsTr("Rename"); onTriggered: ... }
//         MenuSeparator {}
//         MenuItem { text: qsTr("Delete") }
//     }
//
// The entries are the button's children; they go into menu, the style's Menu. What an
// entry does is its triggered(), which stands for the source's onSelected.
// menuOpened() is emitted before the menu opens (popup_menu.dart:1733), menuCanceled()
// when it begins to close without an entry having been triggered (popup_menu.dart:
// 1754-1763: the route's result arrives when it is popped, before its closing
// animation). A button without entries opens nothing (popup_menu.dart:1731-1732).
//
// The button is an IconButton (Standard), 40 x 40 with the padding 8 (popup_menu.dart:1379,
// 1828) and the tap target of the theme around it, with the icon more_horiz where
// Theme.platform is iOS or macOS and more_vert elsewhere (popup_menu.dart:1827;
// icons.dart:20-31, 84). Its color is the theme's icon color, 0xDD000000 and in a dark
// theme white (popup_menu.dart:1831; theme_data.dart:620-622; constants.dart:63, 69),
// which IconButton's state layer follows. An app sets icon.name, iconSize and color as on
// any IconButton.
//
// Where the menu opens (showButtonMenu(), which a click calls): over the button's whole
// box, the tap target included (popup_menu.dart:1708-1714), its top at the box's top. Its
// left edge is at the box's left edge when the box is nearer to the left edge of the
// window than to the right one; otherwise its right edge is at the box's right edge, and
// the surface grows from there (popup_menu.dart:875-887; Menu.growsFromRight). At equal
// distances the reading direction decides. position PopupMenuButton.Under puts the
// menu's top at the box's bottom less half of the button's vertical padding
// (popup_menu.dart:1701-1706); offset moves it (popup_menu.dart:1699-1706). The menu's
// margins keep it 8 from the window's edges (popup_menu.dart:908-925).
//
// tooltip is "Show menu" by default, the source's showMenuTooltip
// (popup_menu.dart:1832; material_localizations.dart:1110), in English for the app to
// translate (docs/decisions/0018). As with every IconButton it is the button's tooltip and
// its name for assistive technology while text is empty.
//
// A click on the button while the menu is open closes the menu and does not open it again:
// the menu's barrier takes the press (Menu.qml).
//
// Known deviations from the source:
// - The expanded state for assistive technology while the menu is open
//   (popup_menu.dart:1827) is not told: Qt Quick's Accessible has no such property.
// - Not ported: child (a button of the app's own), initialValue, the menu's elevation,
//   shadowColor, surfaceTintColor, shape, color, menuPadding, constraints and
//   clipBehavior, splashRadius, enableFeedback, style, useRootNavigator, routeSettings,
//   popUpAnimationStyle, requestFocus, and PopupMenuTheme.
//
// For measuring and tests: background is the button's container (the part the reference
// calls button), menu the menu with its parts.
IconButton {
    id: control

    // The source's PopupMenuPosition (popup_menu_theme.dart:19-25)
    enum Position {
        Over,
        Under
    }

    // widget.position ?? popupMenuTheme.position ?? PopupMenuPosition.over
    // (popup_menu.dart:1695-1696)
    property int position: PopupMenuButton.Over
    // What the menu is moved by (popup_menu.dart:1386)
    property point offset: Qt.point(0, 0)

    // The entries of the menu
    default property alias entries: popupMenu.contentData

    readonly property Menu menu: Menu {
        id: popupMenu

        // An entry was triggered while the menu was open; what decides between selected
        // and canceled when it closes
        property bool selected: false
        property list<QtObject> watched

        function markSelected() {
            popupMenu.selected = true;
        }

        // The menu closes on an entry's triggered() before the entry's own handlers have
        // run, so whether one was triggered is looked at once they are done
        function finish() {
            for (const entry of popupMenu.watched)
                (entry as T.MenuItem)?.triggered.disconnect(popupMenu.markSelected);
            popupMenu.watched = [];
            if (!popupMenu.selected)
                control.menuCanceled();
        }

        onAboutToHide: Qt.callLater(popupMenu.finish)
    }

    signal menuOpened
    signal menuCanceled

    // Opens the menu as a click does
    function showButtonMenu() {
        // popup_menu.dart:1731-1732: nothing to show, nothing happens
        if (popupMenu.count === 0 || popupMenu.visible)
            return;
        control.menuOpened(); // popup_menu.dart:1733

        popupMenu.selected = false;
        const watched = [];
        for (let i = 0; i < popupMenu.count; ++i) {
            const entry = popupMenu.itemAt(i) as T.MenuItem;
            if (entry) {
                entry.triggered.connect(popupMenu.markSelected);
                watched.push(entry);
            }
        }
        popupMenu.watched = watched;

        // popup_menu.dart:1697-1714: the button's box, moved by the offset
        let dy = control.offset.y;
        if (control.position === PopupMenuButton.Under)
            dy += control.height - (control.topPadding + control.bottomPadding) / 2;
        const box = control.mapToItem(null, control.offset.x, dy, control.width, control.height);
        // popup_menu.dart:875-887: the distances of the box to the window's edges
        const window = control.Window.window;
        const left = box.x;
        const right = (window ? window.width : box.x + box.width) - box.x - box.width;
        const fromRight = left > right || (left === right && control.mirrored);
        popupMenu.growsFromRight = fromRight;

        popupMenu.popup(control, control.offset.x, dy);
        // Aligned with the box's right edge: the menu's width is known for sure once it
        // is shown (Menu.qml, hidden entries), so the place follows it
        if (fromRight)
            popupMenu.x = Qt.binding(() => control.offset.x + control.width - popupMenu.width);
    }

    icon.name: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? "more_horiz" : "more_vert"
    color: control.Theme.dark ? "#ffffff" : "#dd000000"
    tooltip: qsTr("Show menu")

    onClicked: control.showButtonMenu()
}
