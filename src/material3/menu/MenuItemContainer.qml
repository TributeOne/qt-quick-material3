// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the surface of
// its Expressive menu item, DropdownMenuItemContent
// (commonMain/androidx/compose/material3/Menu.kt, MenuDefaults.kt) with the numbers of its
// tokens (commonMain/androidx/compose/material3/tokens/SegmentedMenuTokens.kt,
// StandardMenuTokens.kt, VibrantMenuTokens.kt, ShapeTokens.kt). Copyright 2022 The Android Open
// Source Project. Copyright 2025 The Android Open Source Project. Used under the Apache License,
// Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The background of a MenuItem with Theme.Material3Expressive, and nothing an app uses: it may
// change with MenuItem.qml at any time. M is Menu.kt, D MenuDefaults.kt.
//
// It is the entry less its insets, which are the app's, and holds the container, containerItem,
// 4 from the sides of that and in the middle of its height (MenuParts.containerGap()): the
// template gives a background the box of the insets, and takes a place or a size of its own from
// it as soon as an app sets an inset.
//
// - The corners are those of the entry's place in its group: 12 at the top of the first one and
//   at the bottom of the last one, 4 elsewhere, and 4 all around the only one (D:219-229,
//   892-942). A selected entry has 12 all around (tokens/SegmentedMenuTokens.kt:138-139). In a
//   menu with a contentItem of the app's own no entry is known to lie at an end of the surface,
//   and all have the shape of one in the middle.
// - A selected entry is filled, tertiaryContainer, or tertiary in a menu with the vibrant
//   colors (tokens/StandardMenuTokens.kt:99-100, tokens/VibrantMenuTokens.kt:117-118); any
//   other one, a disabled one too, has the color of its group (D:793, 805, 823, 835; M:1366-
//   1368), so nothing is drawn.
// - The state layer has the color of the content on the container (Ripple.kt:780), at the
//   style's opacities, in the shape of the entry.
Item {
    id: root

    required property MenuItem control
    // The menu's list, which knows the colors; null outside of a menu
    readonly property MenuEntries entries: (root.control.menu as Menu)?.entryList ?? null
    readonly property bool vibrant: root.entries?.vibrant ?? false
    readonly property int place: root.control.placeInGroup
    readonly property colorScheme colors: root.control.Theme.colorScheme
    readonly property color groupColor: root.vibrant ? root.colors.tertiaryContainer : root.colors.surfaceContainerLow
    readonly property color selectedColor: root.vibrant ? root.colors.tertiary : root.colors.tertiaryContainer
    readonly property bool filled: root.control.enabled && root.control.checkable && root.control.checked
    readonly property real gap: MenuParts.containerGap(root.control)
    readonly property alias motion: shape
    readonly property Item containerItem: container

    function mixed(from: color, to: color, share: real): color {
        return Qt.rgba(from.r + (to.r - from.r) * share, from.g + (to.g - from.g) * share, from.b + (to.b - from.b) * share, 1);
    }

    Rectangle {
        id: container

        x: 4 // M:2381-2383
        y: root.gap
        width: Math.max(0, root.width - 2 * 4)
        height: Math.max(0, root.height - 2 * root.gap)
        topLeftRadius: shape.topRadius
        topRightRadius: shape.topRadius
        bottomLeftRadius: shape.bottomRadius
        bottomRightRadius: shape.bottomRadius
        color: shape.fill > 0 ? root.mixed(root.groupColor, root.selectedColor, shape.fill) : "#00000000"

        StateLayer {
            id: ink

            anchors.fill: parent
            topLeftRadius: shape.topRadius
            topRightRadius: shape.topRadius
            bottomLeftRadius: shape.bottomRadius
            bottomRightRadius: shape.bottomRadius
            // contentColorFor(color) (Surface.kt:342; ColorScheme.kt:1144)
            color: root.vibrant ? (root.filled ? root.colors.onTertiary : root.colors.onTertiaryContainer) : (root.filled ? root.colors.onTertiaryContainer : root.colors.onSurface)
            enabled: root.control.enabled
            hovered: sensor.hovered
            focused: root.control.visualFocus
            pressed: root.control.down
            pressX: root.control.pressX - root.x - container.x
            pressY: root.control.pressY - root.y - container.y
        }
    }

    MenuShapeMotion {
        id: shape

        restTop: root.place & MenuEntryTracker.First ? 12 : 4
        restBottom: root.place & MenuEntryTracker.Last ? 12 : 4
        otherRadius: 12
        other: root.control.checkable && root.control.checked
        filled: root.filled
        width: container.width
        height: container.height
    }

    // None while the menu closes, as in MenuItem.qml
    HoverSensor {
        id: sensor

        target: root.control
        enabled: !((root.control.menu as Menu)?.closing ?? false)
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
