// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its NavigationBar (navigation_bar.dart:118) with the
// defaults of Material 3 (generated/navigation_bar_defaults_m3.g.dart), inside the insets its
// Scaffold (scaffold.dart) leaves it.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The bar at the bottom of an app with which one goes between its main destinations: the
// source's NavigationBar, an extra type of this style (docs/decisions/0015) on the template
// TabBar, so that it is what ApplicationWindow.footer and Page.footer take and chooses one of
// its destinations as a TabBar chooses a tab:
//
//     ApplicationWindow {
//         footer: NavigationBar {
//             id: bar
//
//             NavigationDestination { text: qsTr("Songs"); icon.name: "library_music" }
//             NavigationDestination { text: qsTr("Search"); icon.name: "search" }
//         }
//
//         StackLayout {
//             anchors.fill: parent
//             currentIndex: bar.currentIndex
//             ...
//         }
//     }
//
// The references NB and DEF below are navigation_bar.dart and
// generated/navigation_bar_defaults_m3.g.dart.
//
// From Qt: the destinations are NavigationDestinations, its children or those of a Repeater,
// and may join and leave at any time; currentIndex is the chosen one, the source's
// selectedIndex, and a tap on a destination chooses it, the source's onDestinationSelected
// with the app's new selectedIndex; itemAt(), addItem(), removeItem() as in every TabBar.
//
// The layout (NB:306-352): barHeight, 80 (DEF:13), the source's height under a name of its
// own, because an item's height is its whole height. The destinations fill the bar's width,
// each as wide as the others, and are barHeight high; a destination that is given a width
// keeps it, as in every TabBar. Inside a destination: NavigationDestination.qml.
//
// primary: the bar reaches under the window's insets at the bottom, the left and the right
// and keeps its destinations out of them (the SafeArea around the bar's SizedBox, NB:312; the
// Scaffold takes only the one at the top away, scaffold.dart:3350-3361), as BottomAppBar does
// (see there): the inset at the bottom makes the bar higher. A bar that is not at the
// window's lower edge has primary: false.
//
// backgroundColor (NB:179) is bound to the default surfaceContainer (DEF:23), indicatorColor
// the indicator's (NB:216), secondaryContainer (DEF:46); an app
// overrides them by assigning. The elevation 3 (DEF:14) is not seen: its shadow and its tint
// are transparent (DEF:26, 29; elevation_overlay.dart:31-39).
//
// labelBehavior (NB:249, 363-380): NavigationBar.AlwaysShow, the default (DEF:15), shows every
// label below its icon, both together in the middle of the bar; NavigationBar.AlwaysHide
// shows none and the icons in the middle; NavigationBar.OnlyShowSelected shows the chosen
// destination's label, which fades in while it and its icon move up into the middle together,
// and fades out on the way back.
//
// Keyboard: every destination is a focus stop. Space, Return and Enter choose it; the left and
// right arrow keys give the focus to the destination beside it, also over a disabled one, and
// choose nothing, as in the source (flutter 3.47.9: widgets/app.dart:1277-1282). Beyond the
// last one the source's go on to what lies there; here the key stays unused.
//
// For assistive technology the bar is a tab list (SemanticsRole.tabBar, NB:315) and its
// destinations its tabs.
//
// Part, for measuring and tests: background is the fill, and the parts of the destinations
// (NavigationDestination.qml).
//
// Known deviation from the source: the on-screen keyboard. The inset at the bottom stays
// behind the keyboard, as with BottomAppBar (see there), which the source's
// maintainBottomViewPadding: true does (NB:275-291); its default false lets it go.
//
// Not ported: animationDuration (500 ms, NB:148, 329), elevation, shadowColor,
// surfaceTintColor, indicatorShape (the stadium, DEF:49), overlayColor, labelTextStyle,
// labelPadding (4 at the top, DEF:66), maintainBottomViewPadding, NavigationBarTheme, the
// look of Material 2, and the destinations of the source's other kinds (any widget in
// destinations).
T.TabBar {
    id: control

    // The source's NavigationDestinationLabelBehavior (NB:363-380), in its order; the values of
    // NavigationMotion.LabelBehavior
    enum LabelBehavior {
        AlwaysShow,
        AlwaysHide,
        OnlyShowSelected
    }

    // DEF:23
    property color backgroundColor: control.Theme.colorScheme.surfaceContainer
    // DEF:46
    property color indicatorColor: control.Theme.colorScheme.secondaryContainer
    // The bar's height without the window's inset (DEF:13)
    property real barHeight: 80
    property int labelBehavior: NavigationBar.AlwaysShow // DEF:15
    property bool primary: true

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + leftPadding + rightPadding)
    implicitHeight: control.barHeight + control.bottomPadding

    // SafeArea outside the SizedBox (NB:312-319)
    topPadding: 0
    leftPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.left : 0
    rightPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.right : 0
    bottomPadding: control.primary && control.Window.contentItem ? control.Window.contentItem.SafeArea.margins.bottom : 0
    // The Row of Expanded destinations (NB:320-352)
    spacing: 0
    position: T.TabBar.Footer

    contentItem: ListView {
        model: control.contentModel
        // Not the bar's: the view would go to it by itself
        currentIndex: -1
        highlightFollowsCurrentItem: false
        // The arrow keys move the focus and not the choice (NavigationDestination.qml)
        keyNavigationEnabled: false
        spacing: control.spacing
        orientation: ListView.Horizontal
        LayoutMirroring.enabled: control.mirrored
        interactive: false
        boundsBehavior: Flickable.StopAtBounds
    }

    background: Rectangle {
        color: control.backgroundColor
    }
}
