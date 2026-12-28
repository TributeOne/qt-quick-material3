// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the room between
// the groups of its Expressive menu and its DropdownMenuGroupLabel
// (commonMain/androidx/compose/material3/MenuDefaults.kt, Menu.kt). Copyright 2025 The Android
// Open Source Project. Copyright 2022 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part
// of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The separator of a Menu between the entries of two groups, and nothing an app uses: it may
// change with Menu.qml at any time (menugroups.h). It takes no input and no focus. M is Menu.kt,
// D MenuDefaults.kt.
//
// - With Theme.Material3Expressive it is the room between two groups: 2 that end the group
//   before, 2 between the two, and 2 that begin the group (D:173, 886-887; M:2378-2379;
//   tokens/SegmentedMenuTokens.kt:160); and, under that, the title of the second group
//   (MenuGroupTitle.qml).
// - In a menu with a contentItem of the app's own, which has one surface for all groups, it is
//   the line of a MenuSeparator of that level in the place of that room.
// - With Theme.Material3 it is the source's divider between two groups (MenuSeparator.qml).
// - Where nothing is shown before it, or nothing of its group, it has no room.
// - A menu that is shown natively has it as the platform's separator (docs/decisions/0022).
T.MenuSeparator {
    id: root

    // The group behind it, null for entries without a group
    property MenuGroup group: null
    // The menu's list, also in a menu with a contentItem of the app's own
    property MenuEntries entries: null
    // Written by the menu (menuentrytracker.h), in one, since the height follows from both:
    // MenuEntryTracker.Follows where entries are shown before it, MenuEntryTracker.Leads where
    // any are in the group behind it
    property int surroundings: 0

    readonly property bool expressive: root.Theme.styleVariant === Theme.Material3Expressive
    readonly property bool plain: root.entries?.plain ?? false
    readonly property real gap: root.surroundings !== (MenuEntryTracker.Follows | MenuEntryTracker.Leads) ? 0 : !root.expressive ? 16 : root.plain ? 5 : 6

    readonly property Item labelItem: title.labelItem
    readonly property Item dividerItem: line.visible ? line.lineItem : null

    implicitWidth: title.implicitWidth
    implicitHeight: root.gap + title.implicitHeight
    visible: root.implicitHeight > 0
    opacity: root.expressive ? 1 : root.entries?.entryOpacity(root.ObjectModel.index) ?? 1

    Divider {
        id: line

        visible: root.gap > 0 && (!root.expressive || root.plain)
        width: root.width
        height: root.gap
        indent: root.expressive ? 12 : 0
        endIndent: root.expressive ? 12 : 0
        Accessible.ignored: true
    }

    MenuGroupTitle {
        id: title

        y: root.gap
        width: root.width
        height: title.implicitHeight
        group: root.expressive && (root.surroundings & MenuEntryTracker.Leads) !== 0 ? root.group : null
        vibrant: root.entries?.vibrant ?? false
        LayoutMirroring.enabled: root.mirrored
    }
}
