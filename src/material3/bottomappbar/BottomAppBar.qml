// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its BottomAppBar (bottom_app_bar.dart) with the
// defaults of Material 3 (generated/bottom_app_bar_defaults_m3.g.dart), inside the insets
// its Scaffold (scaffold.dart) leaves it.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The bar at the bottom of a page: the source's BottomAppBar (bottom_app_bar.dart:72), an
// extra type of this style (docs/decisions/0015) on the template ToolBar, so that it is
// what ApplicationWindow.footer and Page.footer take. It is a plain item as well:
//
//     ApplicationWindow {
//         footer: BottomAppBar {
//             RowLayout {
//                 anchors.fill: parent
//
//                 IconButton { icon.name: "menu"; text: qsTr("Menu") }
//                 IconButton { icon.name: "search"; text: qsTr("Search") }
//             }
//         }
//     }
//
// Short references in this file: BAB bottom_app_bar.dart, BABD
// generated/bottom_app_bar_defaults_m3.g.dart.
//
// What is in it is the app's, the source's child: items declared in the bar are children of
// its contentItem, the box the source gives its child. With anchors.fill: parent an item
// has the tight constraints of that box; without it, it keeps its own size at the box's
// upper left corner.
//
// The bar is barHeight high, 80 (BABD:14), the source's height (BAB:173-177) under a name
// of its own, because an item's height is its whole height. The content's padding,
// verticalContentPadding 12 and horizontalContentPadding 16 (BAB:229), lies inside the 80
// (BAB:222-233): the content is 56 high and 32 narrower than the bar.
//
// primary: the bar reaches under the window's insets at the bottom, the left and the right
// and keeps its content out of them (SafeArea, BAB:238; the Scaffold takes only the one at
// the top away, scaffold.dart:3350-3361). They lie around the 80: the one at the bottom
// makes the bar higher. The insets are the window's (the SafeArea.margins of its content
// item) as the source's MediaQuery has them, and not the bar's own, which Qt measures at
// the place the bar is at: the bar of a page that slides would change its height and its
// content's place on the way. A bar that is not at the window's lower edge has
// primary: false. The insets and the content's padding together are Qt's paddings, so an
// app sets the content's padding and leaves the four paddings alone: with a content padding
// of 0 the content still keeps out of the insets.
//
// color is the source's (BAB:119), bound to the default surfaceContainer (BABD:22); an app
// overrides it by assigning. The elevation 3 (BABD:13) is not seen: its shadow and its tint
// are transparent (BABD:25, 28; elevation_overlay.dart:31-39).
//
// The font the bar's children inherit is bodyMedium (material.dart:471-472, the Material in
// BAB:235-237): the bar's font, which Qt Quick Controls hands on to the controls in it.
//
// For assistive technology the bar is a tool bar, as AppBar is; the source's has no role.
//
// Part, for measuring and tests: background is the fill.
//
// Known deviations from the source:
// - The bar takes every press that its items do not, as Qt's tool bar does, so that none
//   reaches what lies under it. The source's bar has no gesture recognizer; a scroller that
//   asks what takes the press finds the bar here.
// - The on-screen keyboard. The source's Scaffold leaves the bar at the lower edge, behind
//   the keyboard (scaffold.dart:1131, 1142-1151; it is the body that ends above it, 1185),
//   and the bar is 80 high there, because the keyboard has used the inset up (flutter 3.47.9:
//   engine/src/flutter/lib/ui/hooks.dart:238). Here the inset stays, so that nothing is
//   laid out anew while the keyboard comes and goes. An app that lifts the bar above the
//   keyboard itself lets the inset go with primary: ViewInsets.bottom === 0.
//
// Not ported: the notch (shape, notchMargin) and with it the FloatingActionButton and its
// docking, elevation, shadowColor, surfaceTintColor, clipBehavior, BottomAppBarTheme, and
// the look of Material 2.
T.ToolBar {
    id: control

    // BABD:22
    property color color: control.Theme.colorScheme.surfaceContainer
    // The bar's height without the window's inset (BABD:14)
    property real barHeight: 80
    // The space around the content inside the bar (BAB:229)
    property real horizontalContentPadding: 16
    property real verticalContentPadding: 12
    property bool primary: true

    implicitWidth: control.contentWidth + control.leftPadding + control.rightPadding
    implicitHeight: control.barHeight + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.bottom : 0)

    // SafeArea outside the padding (BAB:222-239)
    topPadding: control.verticalContentPadding
    leftPadding: control.horizontalContentPadding + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.left : 0)
    rightPadding: control.horizontalContentPadding + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.right : 0)
    bottomPadding: control.verticalContentPadding + (control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.bottom : 0)

    font: control.Theme.textTheme.bodyMedium.font
    position: T.ToolBar.Footer

    background: Rectangle {
        color: control.color
    }
}
