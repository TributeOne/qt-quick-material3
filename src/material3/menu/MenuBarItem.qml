// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a SubmenuButton in its MenuBar (menu_anchor.dart) with the
// defaults of generated/menu_defaults_m3.g.dart.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// An item of a MenuBar, which makes one for each of its menus: the source's SubmenuButton in a
// MenuBar. MA is menu_anchor.dart, MD generated/menu_defaults_m3.g.dart.
//
// - At least 64 by 48, less with the density of a desktop, with the paddings of an entry
//   (MenuPanel.padding(); MD:130-132, 178-210), the text labelLarge in onSurface, disabled at 0.38
//   (MD:80-96, 172-176), and icon.name, 24, in onSurfaceVariant before it (MD:99-122). Neither
//   shortcuts nor an arrow (MA: _MenuItemLabel.showDecoration).
// - What it shows of its states is in MenuPanelInk.qml. It is the focused one while its menu is
//   open and none of that menu's entries is the current one, and while the keys are in the bar.
// - The "&" of an accelerator is not shown; the line below the letter while Alt is held is not
//   ported.
//
// Known deviations from the source, all of Qt's template: a mouse opens the menu when it goes down,
// where the source waits until it lifts, and gives it up like a finger (below). A press on another
// item closes the open menu at once, also when the finger then moves away; in the source that menu
// stays open. While a finger is on the item, a second one on it is not watched: it opens the menu
// wherever it lifts.
//
// For measuring and tests: labelItem is the text, exactly the box of its line, and iconItem the
// icon, null without one. background is the item's box.
T.MenuBarItem {
    id: control

    readonly property Item labelItem: label
    readonly property Item iconItem: leading.item as Item
    readonly property color contentColor: control.enabled ? control.Theme.colorScheme.onSurface : Qt.alpha(control.Theme.colorScheme.onSurface, 0.38)
    readonly property real iconRoom: leading.active ? 24 + MenuPanel.spacing(control.Theme.visualDensity.baseSizeAdjustment.x) : 0

    // Before the template opens the menu: it opens none that still fades (Menu.qml, endClosing())
    function readyMenu(): void {
        (control.menu as Menu)?.endClosing(control);
    }

    // Not Math.max() for the sizes and the paddings: they are asked while the item is made
    // (MenuParts.larger())
    implicitWidth: MenuParts.larger(control.Theme.visualDensity.adjustedWidth(64), implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: MenuParts.larger(implicitBackgroundHeight, implicitContentHeight + topPadding + bottomPadding)

    horizontalPadding: MenuPanel.padding(control.Theme.visualDensity.baseSizeAdjustment.x, control.Theme.textTheme.labelLarge.fontSize * control.Theme.textScale / 14)
    verticalPadding: MenuParts.larger(0, control.Theme.visualDensity.baseSizeAdjustment.y)
    font: control.Theme.textTheme.labelLarge.font // MD:175
    // As in MenuItem.qml: the bar makes the item under a mouse its current one, and opens its menu
    // while another one is open. Qt has the item under a moving finger hovered too, held by another
    // item or not, whenever something in the window changes (pointerwatch.h).
    hoverEnabled: !PointerWatch.finger

    // The template calls it a menu bar (Qt 6.11.3: qquickmenubaritem.cpp, accessibleRole())
    Accessible.role: Accessible.MenuItem

    // A word still being composed is in a text field's text before the menu opens
    // (textfield/composedtext.h)
    onPressed: ComposedText.commit()

    // A SubmenuButton without children is disabled (MA: 2130). Qt takes only the title from the
    // menu (Qt 6.11.3: qquickmenubaritem.cpp, setMenu()). What an app says of enabled counts again
    // once the menu has an entry, also what it writes until then: that takes an expression away, and
    // could not be told from the value false (qqmlbind.cpp, isCurrent()). Not below a disabled bar:
    // enabled is read as what it comes to there, and the item would be given back that.
    Binding {
        control.enabled: control.menu === null
        when: control.menu !== null && !(control.menu.enabled && control.menu.count > 0) && (control.parent?.enabled ?? true)
        restoreMode: Binding.RestoreBindingOrValue
    }

    // A finger that has moved more than kTouchSlop from where it went down chooses nothing, on the
    // item or beside it, and also not when it comes back (flutter: gestures/recognizer.dart:722-737,
    // gestures/constants.dart:65). The template asks nothing of the kind: triggered(), which makes
    // the bar open or close the menu, follows every release of a finger that the item holds (Qt
    // 6.11.3: qquickmenubaritem.cpp, handleRelease()). So the item lets go of it. No handler takes
    // the finger instead: what scrolls the bar or its page still has to get it. The moves of one
    // frame come as one: a finger that is out and back within it has not left.
    PointHandler {
        id: finger

        property bool dropped: false

        // The handlers of an item have an event before the item (qquickdeliveryagent.cpp,
        // deliverMatchingPointsToItem()), so this is in time for the release too
        function follow(): void {
            const press = finger.point.scenePressPosition;
            const now = finger.point.scenePosition;
            if (finger.dropped || Math.hypot(now.x - press.x, now.y - press.y) <= 18)
                return;
            finger.dropped = true;
            MenuPanel.letGo(control);
        }

        acceptedDevices: PointerDevice.TouchScreen
        onActiveChanged: {
            if (finger.active)
                finger.dropped = false;
            else
                finger.follow();
        }
        onPointChanged: {
            if (finger.active)
                finger.follow();
        }
    }

    // A press closes an open menu; one that is closing has been closed before
    onTriggered: control.readyMenu()
    // While a menu is open, a mouse opens the one of the item it comes to
    onHoveredChanged: {
        if (control.hovered && !control.highlighted && (control.menuBar as MenuBar)?.isOpen())
            control.readyMenu();
    }

    // In a bar that scrolls
    onHighlightedChanged: {
        if (control.highlighted)
            control.ListView.view?.positionViewAtIndex(control.ObjectModel.index, ListView.Contain);
    }

    contentItem: Item {
        implicitWidth: label.implicitWidth + control.iconRoom
        implicitHeight: MenuParts.larger(label.implicitHeight, leading.active ? 24 : 0)

        Loader {
            id: leading

            x: control.mirrored ? parent.width - 24 : 0
            y: (parent.height - 24) / 2
            active: control.icon.name !== ""

            sourceComponent: Icon {
                name: control.icon.name
                color: control.icon.color.a > 0 ? control.icon.color : control.enabled ? control.Theme.colorScheme.onSurfaceVariant : control.contentColor
                LayoutMirroring.enabled: control.mirrored
            }
        }

        Label {
            id: label

            // AlignmentDirectional.centerStart (MD:57)
            x: control.mirrored ? parent.width - control.iconRoom - label.width : control.iconRoom
            y: (parent.height - label.height) / 2
            text: MenuPanel.plain(control.text)
            textFormat: Text.PlainText
            font: control.font
            color: control.contentColor
            lineHeight: control.Theme.textTheme.labelLarge.pixelLineHeightFor(control.font.pixelSize)
            Accessible.ignored: true
        }
    }

    background: MenuPanelInk {
        control: control
        focused: control.highlighted && (control.menu?.visible ? control.menu.currentIndex < 0 : control.menuBar?.activeFocus ?? false)
    }
}
