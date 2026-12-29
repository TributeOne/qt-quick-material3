// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its PopupMenuButton without a child
// (popup_menu.dart), the place of its menu by the _PopupMenuRouteLayout (popup_menu.dart)
// and the adaptive icon Icons.adaptive.more (icons.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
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
//
// The source builds the entries when the menu opens (itemBuilder, popup_menu.dart:1730).
// Where a page has many of these buttons, menuComponent does nearly the same: the menu is
// made the first time it is opened and kept from then on, and until then there is none.
//
//     PopupMenuButton {
//         menuComponent: Menu {
//             MenuItem { text: qsTr("Rename"); onTriggered: ... }
//         }
//     }
//
// menu is null until then. An app that
// reads something anew for every opening does it in the Menu's onAboutToShow. Children of
// the button are not shown when it has a menuComponent.
//
// menuOpened() is emitted before the menu opens (popup_menu.dart:1733), menuCanceled()
// when it begins to close without an entry having been triggered (popup_menu.dart:
// 1754-1763: the route's result arrives when it is popped, before its closing
// animation). A button without entries opens nothing (popup_menu.dart:1731-1732).
//
// The button is an IconButton (Standard), 40 x 40 with the padding 8 (popup_menu.dart:1379,
// 1828) and the tap target of the theme around it (padded on every platform with
// Theme.Material3Expressive, as every IconButton's), with the icon more_horiz where
// Theme.platform is iOS or macOS and more_vert elsewhere (popup_menu.dart:1827;
// icons.dart:20-31, 84). Its color is the theme's icon color, 0xDD000000 and in a dark
// theme white (popup_menu.dart:1831; theme_data.dart:622-624; constants.dart:63, 69),
// which IconButton's state layer follows. An app sets icon.name, iconSize and color as on
// any IconButton. The padding of 8 and the icon size, the icon theme's 24
// (popup_menu.dart:1830; flutter: widgets/icon_theme.dart:64-69,
// widgets/icon_theme_data.dart:51-52), are given to the IconButton as such, so
// with Theme.Material3Expressive they go before the defaults of a sizeVariant: only the
// minimum size of the container follows it, 40 by 40 for the small and the extra small
// button and 96 by 96 for a large one, with the icon of 24 in its middle.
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
// the menu's barrier takes the press (Menu.qml). A click while the menu closes opens it
// again, as in the source, where every opening is a new route.
//
// Known deviations from the source:
// - Opened again while it closes, the menu begins anew from nothing. In the source the new
//   menu opens over the old one, which goes on fading.
// - The entries of a menuComponent are made once, not for every opening.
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
    default property list<QtObject> entries

    // Makes the menu when it is first opened, in place of the entries
    property Component menuComponent

    // With a menuComponent null until the menu was first opened, else until the button is
    // complete: a binding asks with menu?.opened
    readonly property Menu menu: opening.menu

    // The menu and what its present opening comes to
    readonly property QtObject session: QtObject {
        id: opening

        property Menu menu

        // An entry was triggered while the menu was open; what decides between selected
        // and canceled when it closes
        property bool selected: false
        // The menu has begun to close and what came of it is not told yet
        property bool ending: false
        property list<QtObject> watched

        function make(component: Component) {
            opening.menu = component.createObject(control) as Menu;
            opening.menu?.aboutToHide.connect(opening.end);
        }

        function markSelected() {
            opening.selected = true;
        }

        function begin() {
            opening.selected = false;
            const watched = [];
            for (let i = 0; i < opening.menu.count; ++i) {
                const entry = opening.menu.itemAt(i) as T.MenuItem;
                if (entry) {
                    entry.triggered.connect(opening.markSelected);
                    watched.push(entry);
                }
            }
            opening.watched = watched;
        }

        // The menu closes on an entry's triggered() before the entry's own handlers have
        // run, so whether one was triggered is looked at once they are done
        function end() {
            opening.ending = true;
            Qt.callLater(opening.finish);
        }

        function finish() {
            // told already, before the menu was opened again
            if (!opening.ending)
                return;
            opening.ending = false;
            for (const entry of opening.watched)
                (entry as T.MenuItem)?.triggered.disconnect(opening.markSelected);
            opening.watched = [];
            if (!opening.selected)
                control.menuCanceled();
        }

        // An entry may take the page with the button away. A Loader ends the functions here at once
        // and deletes the button later (Qt 6.11.3: qquickloader.cpp, clear()), and the menu closes
        // in between. This comes just before: nobody is left who is told what came of the menu.
        Component.onDestruction: {
            opening.ending = false;
            opening.menu?.aboutToHide.disconnect(opening.end);
        }
    }

    signal menuOpened
    signal menuCanceled

    // Opens the menu as a click does
    function showButtonMenu() {
        // with entries too: the item around the button may open it when it is complete itself,
        // which is before the button is
        if (!opening.menu)
            opening.make(control.menuComponent ?? control.entriesComponent);
        const popupMenu = opening.menu;
        // popup_menu.dart:1731-1732: nothing to show, nothing happens
        if (!popupMenu || popupMenu.count === 0 || (popupMenu.visible && !popupMenu.closing))
            return;
        opening.finish();
        control.menuOpened(); // popup_menu.dart:1733
        opening.begin();

        // A menu is visible for Qt until it has closed, and popup() does nothing for a visible
        // one (Qt 6.11.3: qquickmenu.cpp, setVisible()). Without a parent it has no window; the
        // parent that popup() gives it brings one, and with it the opening, which ends the
        // closing (qquickpopup.cpp, setWindow() and transitionEnter()).
        if (popupMenu.closing) {
            popupMenu.parent = null;
            popupMenu.closing = false;
        }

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
    // iconSize: widget.iconSize ?? popupMenuTheme.iconSize ?? iconTheme.size
    // (popup_menu.dart:1830), the size of the icon theme (flutter:
    // widgets/icon_theme_data.dart:51-52)
    iconSize: 24
    // padding: widget.padding (popup_menu.dart:1379, 1828)
    leftPadding: 8
    rightPadding: 8
    topPadding: 8
    bottomPadding: 8
    tooltip: qsTr("Show menu")

    onClicked: control.showButtonMenu()

    Component.onCompleted: {
        if (!control.menuComponent && !opening.menu)
            opening.make(control.entriesComponent);
    }

    readonly property Component entriesComponent: Component {
        Menu {
            contentData: control.entries
        }
    }
}
