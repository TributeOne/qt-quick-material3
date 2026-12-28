// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the surface of
// its DropdownMenuGroup (commonMain/androidx/compose/material3/Menu.kt, MenuDefaults.kt) with
// the numbers of its tokens (commonMain/androidx/compose/material3/tokens/
// SegmentedMenuTokens.kt, StandardMenuTokens.kt, VibrantMenuTokens.kt, MenuTokens.kt,
// ElevationTokens.kt, ShapeTokens.kt). Copyright 2022 The Android Open Source Project. Copyright
// 2025 The Android Open Source Project. Copyright 2021 The Android Open Source Project. Used
// under the Apache License, Version 2.0, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The surface of one group of a Menu with Theme.Material3Expressive, and nothing an app uses: it
// may change with Menu.qml at any time. M is Menu.kt, D MenuDefaults.kt.
//
// - surfaceContainerLow, or tertiaryContainer in a menu with the vibrant colors
//   (tokens/StandardMenuTokens.kt:32, tokens/VibrantMenuTokens.kt:35), at the elevation 3 of a
//   menu (D:56; tokens/MenuTokens.kt:26, tokens/ElevationTokens.kt:31).
// - The corners are 16 at the top of the first group and at the bottom of the last one, 8
//   elsewhere, and 16 all around the only one (D:197-207, 944-994).
// - A group that a mouse was on since the menu opened and is not on any more has 8 all around
//   (M:286-307, 2289-2301; tokens/SegmentedMenuTokens.kt:103). A finger hovers nothing.
Rectangle {
    id: root

    property bool first: false
    property bool last: false
    property bool vibrant: false
    // Whether a mouse is on the group, and whether one was since the menu opened
    property bool hovered: false
    property bool wasHovered: false

    readonly property Item shadowItem: shadow

    onHoveredChanged: {
        if (root.hovered)
            root.wasHovered = true;
    }

    topLeftRadius: shape.topRadius
    topRightRadius: shape.topRadius
    bottomLeftRadius: shape.bottomRadius
    bottomRightRadius: shape.bottomRadius
    color: root.vibrant ? root.Theme.colorScheme.tertiaryContainer : root.Theme.colorScheme.surfaceContainerLow

    MenuShapeMotion {
        id: shape

        restTop: root.first ? 16 : 8
        restBottom: root.last ? 16 : 8
        otherRadius: 8
        other: root.wasHovered && !root.hovered
        width: root.width
        height: root.height
    }

    ElevationShadow {
        id: shadow

        z: -1
        anchors.fill: parent
        topLeftRadius: shape.topRadius
        topRightRadius: shape.topRadius
        bottomLeftRadius: shape.bottomRadius
        bottomRightRadius: shape.bottomRadius
        elevation: 3
        color: root.Theme.colorScheme.shadow
    }
}
