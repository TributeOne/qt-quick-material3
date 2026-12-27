// SPDX-License-Identifier: BSD-3-Clause
// Derived from Material's library for Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): its
// HorizontalFloatingToolbar (commonMain/androidx/compose/material3/FloatingToolbar.kt) with
// the colors of its tokens (commonMain/androidx/compose/material3/tokens/
// FloatingToolbarTokens.kt), both "Copyright 2024 The Android Open Source Project", and the
// content colors of its color scheme (commonMain/androidx/compose/material3/ColorScheme.kt,
// "Copyright 2021 The Android Open Source Project"). Used under the Apache License, Version
// 2.0, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this
// project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A toolbar that floats over the content of a page, its items in a row: the horizontal
// floating toolbar of Material 3 Expressive, from Compose Material 3, whose
// HorizontalFloatingToolbar it is (FloatingToolbar.kt:175-209, 1476-1560). The original, the
// Material library of Flutter, has none. It is the same in both levels of the style, since
// an app chooses it by name.
//
//     HorizontalFloatingToolbar {
//         id: toolbar
//
//         anchors.horizontalCenter: parent.horizontalCenter
//         anchors.bottom: parent.bottom
//         anchors.bottomMargin: 16
//         expanded: true
//
//         leadingContent: [
//             IconButton {
//                 icon.name: "arrow_back"
//                 text: qsTr("Back")
//                 color: toolbar.toolbarContentColor
//             }
//         ]
//         trailingContent: [
//             IconButton {
//                 icon.name: "more_vert"
//                 text: qsTr("More")
//                 color: toolbar.toolbarContentColor
//             }
//         ]
//
//         IconButton {
//             icon.name: "edit"
//             text: qsTr("Edit")
//             color: toolbar.toolbarContentColor
//         }
//         IconButton {
//             variant: IconButton.Filled
//             icon.name: "add"
//             text: qsTr("Add")
//         }
//     }
//
// - The children are the content, which is always shown. leadingContent and trailingContent
//   are shown before and after it while expanded is true, and come and go by the fast spatial
//   spring of the motion scheme (:1515-1522, 1549-1557; floatingtoolbarlayout.h, which also
//   says what happens when a way is interrupted). expanded is true unless an app says
//   otherwise; the origin has no default for it (:176).
// - Each content is a row of its items, at their own sizes, without a gap (:1520, 1547,
//   1555). The toolbar has 8 around its contents and is at least 64 high (:634, 677-683,
//   1507-1509); it is as wide as its contents, so it is anchored and not stretched. The
//   origin keeps it 16 from the edges of the screen (ScreenOffset, :689), which is for the
//   app to do.
// - colors: HorizontalFloatingToolbar.Standard, the default, or .Vibrant (:761-771,
//   1108-1142): toolbarContainerColor is surfaceContainer or primaryContainer,
//   toolbarContentColor onSurface or onPrimaryContainer; each is a property an app may set.
//   The colors of the floating action button beside the toolbar, which the origin keeps in
//   the same object (:1120-1122, 1137-1139), are the button's own, and a
//   FloatingToolbarFloatingActionButton takes those that go with the toolbar's colors.
// - The toolbar gives its items no color: the origin hands toolbarContentColor down as the
//   content color (:1513), which Qt Quick has no counterpart of, so an item that is to have
//   it reads it, as the icon buttons above.
// - The container is background, in the full shape (:669-670, 1502-1508), without a shadow
//   (:640, 646).
// - floatingActionButton: a button beside the toolbar, as a rule a
//   FloatingToolbarFloatingActionButton (:278-311, 1564-1695). The toolbar is then another
//   one: it has no leading and no trailing content; collapsed, the toolbar is gone and the
//   button is 80, expanded, the toolbar has its length and the button is 56, with a gap of
//   8; the whole is 80 high and always as wide as the expanded toolbar, the gap and 56. The
//   way between is expandedProgress, by the fast spatial spring. The button stands at the
//   end, HorizontalFloatingToolbar.End, or at the start, .Start
//   (floatingActionButtonPosition, :286-287, 1224-1243). The toolbar has the elevation 1
//   while it is expanded (containerElevation, :655-666). See floatingtoolbarlayout.h.
// - leadingItem, contentItem and trailingItem are the boxes of the three contents, null
//   while a content has never had anything.
// - visible of an item stays the app's: an item that an app hides has no place. A Repeater
//   may make the items of a content.
// - The Tab key goes through the leading content, the content and the trailing content.
//   What the toolbar does not show is not reached by it, and the focus never stays there.
// - For assistive technology the toolbar is no element: its items are, those that are shown
//   (:1498-1559).
// - In a mirrored layout (LayoutMirroring) the leading content is at the right.
//
// Known deviations from the origin and what is not ported: see floatingtoolbarlayout.h.
FloatingToolbarLayout {
    id: root

    // toolbarContainerColor and toolbarContentColor (:1108-1142; tokens/FloatingToolbarTokens.kt:42-43, 60-61), the content colors those of
    // contentColorFor (ColorScheme.kt:1103-1111)
    property color toolbarContainerColor: root.colors === FloatingToolbarLayout.Vibrant ? root.Theme.colorScheme.primaryContainer : root.Theme.colorScheme.surfaceContainer
    property color toolbarContentColor: root.colors === FloatingToolbarLayout.Vibrant ? root.Theme.colorScheme.onPrimaryContainer : root.Theme.colorScheme.onSurface

    orientation: Qt.Horizontal
    mirrored: root.LayoutMirroring.enabled

    // The fill in FloatingToolbarDefaults.ContainerShape, with the shadow of a toolbar beside
    // a floating action button (FloatingToolbarContainer.qml)
    background: FloatingToolbarContainer {
        color: root.toolbarContainerColor
        elevation: root.containerElevation
    }
}
