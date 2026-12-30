// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what a MenuItemButton and a SubmenuButton show of their
// states, _MenuButtonDefaultsM3 (generated/menu_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The background of an entry of a menu anchor and of a menu bar's item, and nothing an app uses:
// it may change with MenuItem.qml and MenuBarItem.qml at any time.
//
// Nothing at rest; onSurface at 0.08 hovered, 0.1 focused and 0.1 pressed, with a ripple, in a
// rectangle without round corners (menu_defaults_m3.g.dart:138-151, 161-163). A focus that comes
// with a mouse has 0.08 too, see focusOpacity.
Item {
    id: root

    required property T.AbstractButton control
    // The focus in the source's sense: what the arrow keys and the mouse have chosen
    // (menu_anchor.dart: requestFocusOnHover)
    property bool focused: false
    // It is not seen after a finger (ink_well.dart:1185-1191)
    readonly property bool focusShown: root.focused && PointerWatch.showsFocus
    // The overlay of the focus takes its opacity from all states of the moment it comes, of which a
    // press and a mouse go before the focus (menu_defaults_m3.g.dart:138-151), and keeps it when
    // they have gone (ink_well.dart:1070-1095, ink_highlight.dart:61, 130). The press of a bar's item
    // does not count: its menu opens inside it, where the source asks for the focus when the button
    // is up again (menu_anchor.dart:2354-2363)
    property real focusOpacity: 0.1
    // The opacity of the hover. An entry that is highlighted like one with the focus, as in a
    // DropdownMenu, has that of the focus in every state (dropdown_menu.dart:1053-1066)
    property real hoverOpacity: 0.08
    // Whether a mouse is shown at all; not while the menu closes
    property bool watching: true

    onFocusShownChanged: {
        if (!root.focusShown)
            return;
        const pressed = root.control.down && (root.control as T.MenuBarItem) === null;
        root.focusOpacity = !pressed && root.control.hovered && !PointerWatch.finger ? 0.08 : 0.1;
    }

    implicitHeight: root.control.Theme.visualDensity.adjustedHeight(48) // menu_defaults_m3.g.dart:131

    HoverSensor {
        id: sensor

        target: root.control
        enabled: root.watching && root.control.enabled
    }

    StateLayer {
        id: ink

        anchors.fill: parent
        color: root.control.Theme.colorScheme.onSurface
        hoverOpacity: root.hoverOpacity
        focusOpacity: root.focusOpacity
        pressedOpacity: 0.1
        enabled: root.control.enabled
        hovered: sensor.hovered
        focused: root.focusShown
        pressed: root.control.down
        pressX: root.control.pressX - root.x
        pressY: root.control.pressY - root.y
    }

    Connections {
        // only a release is a tap (StateLayer.confirm)
        function onDownChanged() {
            if (!root.control.down)
                ink.cancel();
        }

        function onReleased() {
            ink.confirm();
        }

        target: root.control
    }
}
