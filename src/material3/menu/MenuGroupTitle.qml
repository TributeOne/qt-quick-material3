// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// DropdownMenuGroupLabel (commonMain/androidx/compose/material3/MenuDefaults.kt, Menu.kt). Copyright 2025 The Android
// Open Source Project. Copyright 2022 The Android Open Source Project. Used under the Apache
// License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part
// of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The title of a MenuGroup with Theme.Material3Expressive, above its entries, and nothing an app
// uses: it may change with Menu.qml at any time. M is Menu.kt, D MenuDefaults.kt.
//
// The style labelLarge in the middle of at least 32, 12 from the start and 4 from the end, in a
// box of at most 280 at the start (D:186-187, 311-333; M:2388-2394), in the color of the content
// of the group (Surface.kt:104). Without a title it has no height.
Item {
    id: root

    property MenuGroup group: null
    property bool vibrant: false
    readonly property string title: root.group?.title ?? ""

    readonly property Item labelItem: root.title !== "" ? label : null

    // The width in which the title breaks into lines, taken as in MenuItemContent.qml. Its
    // height is written when it changes: one line of it is no change.
    property real breakWidth: 280
    readonly property real room: Math.max(0, root.breakWidth - 16)
    property real titleHeight: 20

    function takeWidth(): void {
        if (root.width > 0)
            root.breakWidth = Math.min(280, root.width);
    }

    implicitWidth: root.title !== "" ? Math.max(112, Math.min(280, MenuMotion.textWidth(root.title, root.Theme.textTheme.labelLarge.font) + 16)) : 0
    implicitHeight: root.title !== "" ? Math.max(32, root.titleHeight) : 0
    onWidthChanged: Qt.callLater(root.takeWidth)

    Label {
        id: label

        visible: root.title !== ""
        x: root.LayoutMirroring.enabled ? root.width - 12 - label.width : 12
        y: (root.height - label.height) / 2
        width: label.implicitWidth <= root.room + 0.01 ? label.implicitWidth : root.room
        text: root.title
        textFormat: Text.PlainText
        font: root.Theme.textTheme.labelLarge.font
        lineHeight: root.Theme.textTheme.labelLarge.pixelLineHeight
        color: root.vibrant ? root.Theme.colorScheme.onTertiaryContainer : root.Theme.colorScheme.onSurface
        wrapMode: Text.Wrap
        onHeightChanged: root.titleHeight = label.height
    }
}
