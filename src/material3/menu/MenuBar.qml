// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MenuBar (menu_anchor.dart) with the defaults of
// generated/menu_defaults_m3.g.dart.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A bar of menus: the source's MenuBar. MA is menu_anchor.dart, MD
// generated/menu_defaults_m3.g.dart.
//
//     ApplicationWindow {
//         menuBar: MenuBar {
//             Menu {
//                 title: qsTr("&File")
//
//                 MenuItem { text: qsTr("New"); action: newAction }
//             }
//
//             Menu {
//                 title: qsTr("&View")
//
//                 MenuItem { text: qsTr("Status bar"); checkable: true }
//             }
//         }
//     }
//
// - The surface is surfaceContainer without a tint, with the corner radius 4 and the elevation 3
//   (MD:11-46). The items are in a row, 4 from its sides (MD:42-46; MA:
//   _kTopLevelMenuHorizontalMinPadding), and it is as high as they are. A bar too narrow for its
//   items scrolls (MA: _MenuPanel), with a ScrollBar at its lower edge that comes with the
//   scrolling and the mouse and goes again: the bar is never opened (MA:3787-3805, 2816-2840).
// - Each Menu gets an item, MenuBarItem.qml. Its menu opens below it (Menu.qml).
// - A press opens the menu of an item and closes it again. While a menu is open, the item under a
//   mouse opens its own; before that the mouse opens nothing (MA: SubmenuButton).
// - Keys are the template's. In an open menu Right and Left go to the next and the previous item
//   and open its menu, from an entry with a submenu into that first; they go around the ends, pass
//   over disabled items, and are exchanged in a mirrored layout. Down goes to the first entry;
//   Escape closes all menus. On platforms where Qt has it, Alt goes to the bar, and Alt with the
//   letter after a "&" opens that menu; with the keys in the bar the letter alone does.
// - On macOS Qt shows the menus in the bar of the system: this one is not visible there, and the
//   menus have the look of the system. An app that wants the bar in its window sets
//   Qt::AA_DontUseNativeMenuBar before the bar is made. The style leaves that to Qt.
// - An item whose menu is empty or disabled is disabled (MA: SubmenuButton).
//
// With Material 3 Expressive the bar is the same: Compose Material 3 1.5.0 has no menu bar. Its
// menus take the form of that level.
//
// Known deviations from the source: Up on an item closes its menu, where the source goes to the
// last entry. While no menu is open but the keys are in the bar, Left and Right stop at a disabled
// item too, which shows and opens nothing.
//
// For measuring and tests: background holds the surface, surfaceItem; the items are itemAt(i).
T.MenuBar {
    id: control

    readonly property Item surfaceItem: surface

    // The size of the items. The template's contentWidth and contentHeight are those of the moment
    // an item was added (Qt 6.11.3: qquickmenubar.cpp, itemAdded(); found by test).
    function rowWidth(): real {
        let width = Math.max(0, control.count - 1) * control.spacing;
        for (let i = 0; i < control.count; ++i)
            width += control.itemAt(i)?.implicitWidth ?? 0;
        return width;
    }

    function rowHeight(): real {
        let height = 0;
        for (let i = 0; i < control.count; ++i)
            height = Math.max(height, control.itemAt(i)?.implicitHeight ?? 0);
        return height;
    }

    // Whether a menu is open, and not only fading
    function isOpen(): bool {
        for (let i = 0; i < control.count; ++i) {
            const menu = (control.itemAt(i) as T.MenuBarItem)?.menu as Menu;
            if (menu?.visible && !menu.closing)
                return true;
        }
        return false;
    }

    function currentPlace(): int {
        for (let i = 0; i < control.count; ++i) {
            if ((control.itemAt(i) as T.MenuBarItem)?.highlighted)
                return i;
        }
        return -1;
    }

    // Whether the letter is one of a disabled item alone, whose menu the template opens too (Qt
    // 6.11.3: qquickmenubar.cpp, keyPressEvent())
    function isLetterOfDisabled(key: int): bool {
        let found = false;
        for (let i = 0; i < control.count; ++i) {
            const item = control.itemAt(i) as T.MenuBarItem;
            if (item === null || MenuPanel.letterOf(item.text) !== key)
                continue;
            if (item.enabled)
                return false;
            found = true;
        }
        return found;
    }

    // In a bar that scrolls: only a step by the keys brings its item into view. A mouse that comes
    // to an item, a press and a tap ask for the focus and no more (MA: 2266-2286, 2242-2251,
    // 2352-2368), the step goes through the traversal (MA: 2467-2485; flutter 3.41.7:
    // widgets/focus_traversal.dart:205-220).
    function showItem(index: int): void {
        row.positionViewAtIndex(index, ListView.Contain);
    }

    // Before the template's keys, which stop at disabled items and open their menus, and open no
    // menu that still fades (Qt 6.11.3: qquickmenubar.cpp, activateNextItem(), openCurrentMenu())
    function beforeKey(event: var): void {
        event.accepted = event.text !== "" && event.modifiers === Qt.NoModifier && control.isLetterOfDisabled(event.key);
        if (event.accepted)
            return;
        const from = control.currentPlace();
        if (event.key === Qt.Key_Down) {
            if (from < 0)
                return;
            const item = control.itemAt(from) as MenuBarItem;
            if (item?.enabled)
                item.readyMenu();
            else
                event.accepted = true;
            return;
        }
        if (event.key !== Qt.Key_Left && event.key !== Qt.Key_Right)
            return;
        // the template goes to the first or the last item from none
        const forward = control.mirrored === (event.key === Qt.Key_Left);
        const step = forward ? 1 : control.count - 1;
        const next = from < 0 ? (forward ? 0 : control.count - 1) : (from + step) % control.count;
        if (from < 0 || !control.isOpen()) {
            control.showItem(next);
            return;
        }
        let to = next;
        while (to !== from && !control.itemAt(to).enabled)
            to = (to + step) % control.count;
        const item = control.itemAt(to) as MenuBarItem;
        // the template goes to the next one itself; triggered() opens the menu of another
        event.accepted = to !== next || to === from;
        if (to === from || item === null)
            return;
        control.showItem(to);
        if (to === next)
            item.readyMenu();
        else
            item.triggered();
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, control.rowWidth() + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, control.rowHeight() + topPadding + bottomPadding)

    // MD:42-46; a density wider than the standard one adds to it (MA: _MenuPanel)
    horizontalPadding: 4 + Math.max(0, control.Theme.visualDensity.baseSizeAdjustment.x)
    verticalPadding: 0
    spacing: 0

    delegate: MenuBarItem {}

    Keys.onPressed: event => control.beforeKey(event)
    // Alt takes the keys to the bar and its first item (Qt 6.11.3: qquickmenubar.cpp,
    // eventFilter()). Not another item: the bar has the keys for a moment too when a press closes
    // a menu.
    onActiveFocusChanged: {
        if (control.activeFocus && control.currentPlace() === 0)
            control.showItem(0);
    }

    contentItem: ListView {
        id: row

        orientation: ListView.Horizontal
        layoutDirection: control.mirrored ? Qt.RightToLeft : Qt.LeftToRight
        LayoutMirroring.enabled: false
        spacing: control.spacing
        model: control.contentModel
        // the bar has the current item, as in MenuEntries.qml
        currentIndex: -1
        highlightFollowsCurrentItem: false
        keyNavigationEnabled: false
        interactive: control.rowWidth() > row.width
        // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
        acceptedButtons: Qt.NoButton
        boundsBehavior: Flickable.StopAtBounds
        clip: row.interactive

        T.ScrollBar.horizontal: ScrollBar {
            id: rowBar

            Accessible.ignored: true
            // as that of a menu (MenuParts.scrollBar)
            Component.onCompleted: (rowBar.background as ScrollbarLook).ignoresInsets = true
        }
    }

    background: Item {
        ElevationShadow {
            // A native bar has the height 0 and shows none of this. Qt gives it its height back
            // while an item around it goes, when the shadow's bindings find nothing any more (Qt
            // 6.11.3: qquickmenubar.cpp, removeNativeMenuBar()). So the shadow is not resized then:
            // this binding does not run (qqmlbinding.cpp, update()), one of anchors.fill would.
            readonly property Item room: parent.height > 0 ? parent : null

            anchors.fill: room
            radius: 4 // MD:18-20
            elevation: 3 // MD:13
            color: control.Theme.colorScheme.shadow // MD:33
        }

        Rectangle {
            id: surface

            anchors.fill: parent
            radius: 4 // MD:18-20
            color: control.Theme.colorScheme.surfaceContainer // MD:28
        }
    }
}
