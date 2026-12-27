// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// FlexibleBottomAppBar with the defaults of its BottomAppBarDefaults
// (commonMain/androidx/compose/material3/AppBar.kt, "Copyright 2021 The Android Open Source
// Project") and the content color of its color scheme
// (commonMain/androidx/compose/material3/ColorScheme.kt, "Copyright 2021 The Android Open
// Source Project"), with the numbers of its tokens
// (commonMain/androidx/compose/material3/tokens/DockedToolbarTokens.kt, "Copyright 2025 The
// Android Open Source Project", tokens/BottomAppBarTokens.kt, "Copyright 2022 The Android
// Open Source Project", and tokens/AppBarTokens.kt, "Copyright 2024 The Android Open Source
// Project"). Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The Qt
// integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A bar at the bottom of a page whose items are spread over its width: the docked toolbar of
// Material 3 Expressive, from Compose Material 3, whose FlexibleBottomAppBar it is
// (AppBar.kt:1286-1388). The original, the Material library of Flutter, has none. It is the
// same in both levels of the style, since an app chooses it by name, and nothing of it
// moves.
//
//     footer: FlexibleBottomAppBar {
//         IconButton {
//             icon.name: "arrow_back"
//             text: qsTr("Back")
//         }
//         IconButton {
//             icon.name: "edit"
//             text: qsTr("Edit")
//         }
//         IconButton {
//             icon.name: "more_vert"
//             text: qsTr("More")
//         }
//     }
//
// - The children are its items, each at its own size, in the middle of the height (:1385).
//   horizontalArrangement says how they share the width: FlexibleBottomAppBar.Flexible, the
//   default, the first at the start, the last at the end and the same room between each
//   two (BottomAppBarDefaults.FlexibleHorizontalArrangement, :2355), or
//   FlexibleBottomAppBar.FlexibleFixed, 32 apart and together in the middle
//   (FlexibleFixedHorizontalArrangement, :2360-2361; flexiblebottomappbarrow.h).
// - It is 64 high, or as expandedHeight says where that is a height (:1299-1304, 2352;
//   tokens/DockedToolbarTokens.kt:28-29), with 16 before and after its items and nothing
//   above and below them (:2342-2346; tokens/DockedToolbarTokens.kt:31-32, 43-44), as wide
//   as it is made (:1380).
// - containerColor is surfaceContainer (:2311-2312; tokens/BottomAppBarTokens.kt:24-25),
//   without the tint of an elevation (:1309; tokens/AppBarTokens.kt:31-32) and without a
//   shape (:1362; tokens/BottomAppBarTokens.kt:33-34); contentColor is the content color of
//   it, onSurface (:1289; ColorScheme.kt:1111). The bar gives its items no color: the origin
//   hands contentColor down as the content color, which Qt Quick has no counterpart of, so
//   an item that is to have it reads it.
// - primary: the bar is at the bottom of the window and keeps its items out of what the
//   system covers there, at the sides and below, by which it is higher
//   (BottomAppBarDefaults.windowInsets, :1381, 2329-2335); true unless an app says
//   otherwise, as with the style's BottomAppBar.
// - It is built on the ToolBar of QtQuick.Templates as the style's BottomAppBar is, so it
//   may be the footer of a window or a page, and is a tool bar for assistive technology,
//   where the origin's has no semantics of its own.
// - BottomAppBar is another component: the original's bar, 80 high, which places nothing
//   and takes a layout of its app. This one is the origin's newer bar, lower and with its
//   own arrangement.
//
// Not ported: scrollBehavior, which makes the bar lower as the content scrolls and lets it be
// dragged (:1295, 1331-1352, 1365-1377); a padding and insets of an app's own beyond the
// template's paddings; other arrangements than the two.
T.ToolBar {
    id: control

    // The values of FlexibleBottomAppBarRow.Arrangement
    enum HorizontalArrangement {
        Flexible,
        FlexibleFixed
    }

    // BottomAppBarDefaults.containerColor (:2311-2312; tokens/BottomAppBarTokens.kt:24-25)
    property color containerColor: control.Theme.colorScheme.surfaceContainer
    // contentColorFor(containerColor) (:1289; ColorScheme.kt:1111)
    property color contentColor: control.Theme.colorScheme.onSurface
    property int horizontalArrangement: FlexibleBottomAppBar.Flexible
    // BottomAppBarDefaults.FlexibleBottomAppBarHeight (:2352;
    // tokens/DockedToolbarTokens.kt:28-29)
    property real expandedHeight: 64
    property bool primary: true

    // What is no height is the default (:1299-1304)
    readonly property real containerHeight: isFinite(control.expandedHeight) && control.expandedHeight > 0 ? control.expandedHeight : 64

    implicitWidth: control.implicitContentWidth + control.leftPadding + control.rightPadding
    implicitHeight: control.containerHeight + control.bottomPadding

    // FlexibleContentPadding (:2342-2346; tokens/DockedToolbarTokens.kt:31-32, 43-44), inside
    // BottomAppBarDefaults.windowInsets (:1381, 2329-2335)
    topPadding: 0
    leftPadding: 16 + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.left : 0)
    rightPadding: 16 + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.right : 0)
    bottomPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.bottom : 0

    position: T.ToolBar.Footer

    contentItem: FlexibleBottomAppBarRow {
        arrangement: control.horizontalArrangement === FlexibleBottomAppBar.FlexibleFixed ? FlexibleBottomAppBarRow.Fixed : FlexibleBottomAppBarRow.SpaceBetween
        mirrored: control.mirrored
    }

    // Surface(color = containerColor), CornerNone (:1357-1362)
    background: Rectangle {
        color: control.containerColor
    }
}
