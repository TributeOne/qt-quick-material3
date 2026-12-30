// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its PopupMenuDivider (popup_menu.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md.
// With Material 3 Expressive: the room around the line, from Material's library for Jetpack
// Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3,
// commonMain/androidx/compose/material3/MenuDefaults.kt). Copyright 2025 The Android Open Source
// Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The line between entries of a menu: the source's PopupMenuDivider, which is its Divider
// in an entry of the height 16 (popup_menu.dart:46, 117, 177-184). The line is the
// Divider's: 1 thick, in the color outlineVariant, across the whole width, in the middle
// of the height (Divider.qml).
//
// In a menu it is an entry like the others: it is counted, and it fades in at its place
// while the menu opens (popup_menu.dart:719-726). Outside a menu, in a layout for
// example, it is a plain line with the opacity 1; it has no width of its own, so give it
// one (Layout.fillWidth).
//
// With Theme.Material3Expressive the line has 12 at its sides and 2 above and below, as in the
// groups of Compose's menu (compose material3: MenuDefaults.kt:179-180, and its use in the
// library's sample). It stays a line in its group: two groups are made with MenuGroup.
//
// Not ported: the arguments thickness, indent, endIndent, radius and color of the source's
// PopupMenuDivider (popup_menu.dart:122-160). An app that needs them replaces contentItem
// with a Divider of its own.
//
// For measuring and tests: dividerItem is the line, the part the reference calls divider.
T.MenuSeparator {
    id: control

    readonly property Item dividerItem: divider.lineItem
    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitContentHeight + topPadding + bottomPadding)

    // popup_menu.dart:763, the entry's fade while its menu opens and closes. Asked as in
    // MenuItem.qml, also while the list is deleted.
    opacity: {
        const list = control.ListView.view as MenuEntries;
        return MenuPanel.isAlive(list) ? list.entryOpacity(control.ObjectModel.index) : 1;
    }

    contentItem: Divider {
        id: divider

        // _kMenuDividerHeight, popup_menu.dart:46; with Material 3 Expressive the padding of 2
        // above and below the line and 12 at its sides (compose material3:
        // MenuDefaults.kt:179-180)
        implicitHeight: control.expressive ? 5 : 16
        indent: control.expressive ? 12 : 0
        endIndent: control.expressive ? 12 : 0
    }
}
