// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// VerticalFloatingToolbar (commonMain/androidx/compose/material3/FloatingToolbar.kt) with
// the colors of its tokens (commonMain/androidx/compose/material3/tokens/
// FloatingToolbarTokens.kt), both "Copyright 2024 The Android Open Source Project", and the
// content colors of its color scheme (commonMain/androidx/compose/material3/ColorScheme.kt,
// "Copyright 2021 The Android Open Source Project"). Used under the Apache License, Version
// 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A toolbar that floats over the content of a page, its items in a column: the vertical
// floating toolbar of Material 3 Expressive, from Compose Material 3, whose
// VerticalFloatingToolbar it is (FloatingToolbar.kt:351-385, 1699-1784). The original, the
// Material library of Flutter, has none. It is the same in both levels of the style, since
// an app chooses it by name.
//
// It is a HorizontalFloatingToolbar turned by a quarter (HorizontalFloatingToolbar.qml): the
// children are the content, leadingContent stands above it and trailingContent below it
// while expanded is true (:1739-1746, 1773-1781), each a column of its items (:1744, 1771,
// 1779); it has 8 around its contents and is at least 64 wide (:1731-1733), and as high as
// its contents. colors, the four colors, background, leadingItem, contentItem and
// trailingItem are those of the horizontal toolbar, and so is floatingActionButton, a button
// below the toolbar, VerticalFloatingToolbar.Bottom, or above it, .Top
// (floatingActionButtonPosition, :455-456, 1251-1270, 1788-1919): the whole is then 80 wide.
// A mirrored layout changes only the side at which a narrower item of a column stands.
//
// Known deviations from the origin and what is not ported: see floatingtoolbarlayout.h.
FloatingToolbarLayout {
    id: root

    // toolbarContainerColor and toolbarContentColor (:1108-1142; tokens/FloatingToolbarTokens.kt:42-43, 60-61), the content colors those of
    // contentColorFor (ColorScheme.kt:1103-1111)
    property color toolbarContainerColor: root.colors === FloatingToolbarLayout.Vibrant ? root.Theme.colorScheme.primaryContainer : root.Theme.colorScheme.surfaceContainer
    property color toolbarContentColor: root.colors === FloatingToolbarLayout.Vibrant ? root.Theme.colorScheme.onPrimaryContainer : root.Theme.colorScheme.onSurface

    orientation: Qt.Vertical
    mirrored: root.LayoutMirroring.enabled

    // The fill in FloatingToolbarDefaults.ContainerShape, with the shadow of a toolbar beside
    // a floating action button (FloatingToolbarContainer.qml)
    background: FloatingToolbarContainer {
        color: root.toolbarContainerColor
        elevation: root.containerElevation
    }
}
