// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationDrawer (navigation_drawer.dart:62) and
// the Material 3 defaults (generated/navigation_drawer_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// A drawer with the destinations of an app, one of which is chosen: an extra type of this
// style (docs/decisions/0015) on its Drawer, which has all of how it opens, closes and is
// dragged (Drawer.qml). The references ND and DEF below are navigation_drawer.dart and
// generated/navigation_drawer_defaults_m3.g.dart.
//
//     NavigationDrawer {
//         id: drawer
//
//         selectedIndex: page.index
//         onDestinationSelected: index => {
//             page.index = index;
//             drawer.close();
//         }
//
//         NavigationDrawerDestination { text: qsTr("Songs"); icon.name: "library_music" }
//         NavigationDrawerDestination { text: qsTr("Search"); icon.name: "search" }
//         Divider { width: parent.width; indent: 28; endIndent: 28 }
//         NavigationDrawerDestination { text: qsTr("Settings"); icon.name: "settings" }
//     }
//
// Its children are the source's children: destinations and anything else, one below the other
// in the order they are declared in, as wide as they say; a list that does not fit scrolls.
// The destinations are counted without the others (ND:163-189). A Repeater among them gives as
// many as it has.
//
// - selectedIndex: the chosen destination, 0 at first; one that is none, -1, chooses nothing
//   (ND:142-147). A tap does not change it: destinationSelected(index) tells of the tap, also
//   on the chosen one, and the app sets selectedIndex (ND:149-154, 180).
// - header, footer: an item above the list and one below it, which do not scroll
//   (ND:132-140, 199-210), each in the middle at its own width, as the source's Column has them;
//   for one as wide as the drawer, width: parent ? parent.width : 0, as it has no parent at
//   first.
// - tilePadding: the room at the left and at the right of a destination, 12 (ND:77, 156-159).
// - indicatorColor: secondaryContainer (DEF:33).
// - backgroundColor, elevation, shadowColor, surfaceTintColor: Drawer's, which has the same
//   defaults (DEF:13, 24-30).
//
// The content keeps out of the window's insets at the top and at the drawer's side, not at the
// bottom (SafeArea(bottom: false), ND:197-198; the Scaffold takes the inset at the far side away,
// scaffold.dart:3137-3141, 3164-3168): there the list has the inset below its last child, as a
// ListView of the source without a padding (flutter 3.47.9: widgets/scroll_view.dart:902-925),
// and a footer is given none.
//
// Keyboard: every destination is a focus stop; Space, Return and Enter choose it, the arrows up
// and down go to the next one that is enabled. One that gets the focus by a key is scrolled
// into view.
//
// Material 3 Expressive: the drawer's springs are Drawer's. The destinations have no other form
// there (NavigationDrawerDestination.qml).
//
// Parts, for measuring and tests: background, the surface; flickable, the list, also for a
// ScrollBar (flickable.ScrollBar.vertical).
//
// Known deviations from the source: all of its children are there from the beginning, where the
// source's ListView builds the ones that show. An index that changes while the drawer is closed
// moves the indicators there, unseen. The source's desktop platforms put a scrollbar on the
// list; here the app does (flickable).
// Not ported: indicatorShape (the stadium, DEF:15), tilePadding of each side by itself, the
// NavigationDrawerTheme with its tileHeight, indicatorSize, labelTextStyle and iconTheme.
Drawer {
    id: control

    default property alias destinations: list.data

    property int selectedIndex: 0 // ND:76
    property Item header: null
    property Item footer: null
    property real tilePadding: 12 // ND:77
    property color indicatorColor: control.Theme.colorScheme.secondaryContainer // DEF:33

    readonly property Flickable flickable: flick

    signal destinationSelected(index: int)

    QtObject {
        id: inner

        // The destinations in the order they stand in the list
        property list<NavigationDrawerDestination> known

        // Counts the destinations and gives each its place and what it takes from the drawer
        // (_NavigationDrawerDestinationInfo, ND:163-189)
        function count(): void {
            const found = [];
            for (const child of list.children) {
                const destination = child as NavigationDrawerDestination;
                if (destination !== null)
                    found.push(destination);
            }
            for (const gone of inner.known) {
                if (gone !== null && found.indexOf(gone) < 0) {
                    gone.chosen.disconnect(control.destinationSelected);
                    gone.stepped.disconnect(inner.step);
                }
            }
            for (let i = 0; i < found.length; ++i) {
                const destination = found[i];
                destination.index = i;
                destination.count = found.length;
                if (inner.known.indexOf(destination) >= 0)
                    continue;
                destination.selected = Qt.binding(() => destination.index === control.selectedIndex);
                destination.indicatorColor = Qt.binding(() => control.indicatorColor);
                destination.tilePadding = Qt.binding(() => control.tilePadding);
                destination.chosen.connect(control.destinationSelected);
                destination.stepped.connect(inner.step);
            }
            inner.known = found;
        }

        // The arrow keys: to the next enabled destination that way
        function step(from: int, by: int): void {
            for (let i = from + by; i >= 0 && i < inner.known.length; i += by) {
                if (inner.known[i].enabled && inner.known[i].visible) {
                    inner.known[i].forceActiveFocus(by > 0 ? Qt.TabFocusReason : Qt.BacktabFocusReason);
                    return;
                }
            }
        }
    }

    // A Repeater puts what it made in its place after it has told of it
    Connections {
        function onChildrenChanged() {
            inner.count();
            Qt.callLater(inner.count);
        }

        target: list
    }

    Component.onCompleted: inner.count()
    // The source takes the list away with the drawer (drawer.dart:721-740): it begins at its top
    onClosed: {
        flick.cancelFlick();
        flick.contentY = 0;
    }

    // The header and the footer in the middle of their rows (the source's Column, ND:199)
    Binding {
        target: control.header
        property: "parent"
        value: headerBox
    }

    Binding {
        target: control.header
        property: "x"
        value: control.header ? (headerBox.width - control.header.width) / 2 : 0
    }

    Binding {
        target: control.footer
        property: "parent"
        value: footerBox
    }

    Binding {
        target: control.footer
        property: "x"
        value: control.footer ? (footerBox.width - control.footer.width) / 2 : 0
    }

    contentItem: Item {
        id: content

        // The scaffold takes the inset at the side the drawer does not touch away
        // (scaffold.dart:3137-3141, 3164-3168)
        readonly property Item overlay: control.T.Overlay.overlay
        readonly property bool atRight: control.edge === Qt.RightEdge

        Item {
            id: safe

            readonly property real insetLeft: content.overlay && !content.atRight ? content.overlay.SafeArea.margins.left : 0
            readonly property real insetRight: content.overlay && content.atRight ? content.overlay.SafeArea.margins.right : 0

            x: safe.insetLeft
            y: content.overlay ? content.overlay.SafeArea.margins.top : 0
            width: content.width - safe.insetLeft - safe.insetRight
            height: content.height - safe.y

            Item {
                id: headerBox

                width: parent.width
                height: control.header && control.header.visible ? control.header.height : 0
            }

            Flickable {
                id: flick

                y: headerBox.height
                width: parent.width
                height: Math.max(0, footerBox.y - flick.y)
                contentWidth: flick.width
                contentHeight: list.height
                bottomMargin: content.overlay ? content.overlay.SafeArea.margins.bottom : 0
                clip: true
                // A mouse does not drag (flutter 3.47.9:
                // widgets/scroll_configuration.dart:29-38, 120)
                acceptedButtons: Qt.NoButton
                flickableDirection: Flickable.VerticalFlick
                // BouncingScrollPhysics on iOS and macOS, ClampingScrollPhysics elsewhere
                // (flutter: widgets/scroll_configuration.dart:243-257)
                boundsBehavior: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? Flickable.DragAndOvershootBounds : Flickable.StopAtBounds

                // What has the focus in the list, when a key gave it
                readonly property Item focused: {
                    const item = flick.Window.activeFocusItem as T.AbstractButton;
                    return item !== null && item.visualFocus && inner.known.indexOf(item) >= 0 ? item : null;
                }

                // The source shows what gets the focus by a key (flutter:
                // widgets/focus_traversal.dart, requestFocusCallback)
                onFocusedChanged: {
                    if (flick.focused !== null)
                        flick.contentY = Reveal.offset(flick, flick.focused.y, flick.focused.y + flick.focused.height);
                }

                Column {
                    id: list

                    width: flick.width
                }
            }

            Item {
                id: footerBox

                y: parent.height - footerBox.height
                width: parent.width
                height: control.footer && control.footer.visible ? control.footer.height : 0
            }
        }
    }
}
