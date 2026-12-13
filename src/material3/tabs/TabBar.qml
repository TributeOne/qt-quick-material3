// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its TabBar (tabs.dart:1036) with the Material 3
// defaults (generated/tabs_defaults_m3.g.dart) and its indicator (tab_indicator.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's TabBar: the source's TabBar, a row of tabs of which one is chosen.
//
//     TabBar {
//         width: 360
//
//         TabButton { text: qsTr("Artists") }
//         TabButton { text: qsTr("Albums") }
//     }
//
// The references TB and DEF below are tabs.dart and generated/tabs_defaults_m3.g.dart.
//
// From Qt: the tabs are TabButtons, its children or those of a Repeater, and may join and
// leave at any time; currentIndex is the chosen one; itemAt(), addItem(), removeItem(),
// spacing, position, contentWidth and contentHeight are as in every TabBar.
//
// variant chooses between the source's two constructors: TabBar.Primary and TabBar.Secondary
// (TabBar.secondary(), TB:1116).
//
// The layout (TB:2200-2232): all tabs are equally wide and fill the bar, and a tab that is
// given a width keeps it, unless the bar scrolls. They are as high as the highest: 48, or 74
// where one has a text and an icon (TabButton.qml). In a bar that is higher they lie in its
// middle. With scrollable every tab is as wide as its label and the padding beside it, the
// first begins 52 after the
// start of the bar (TabAlignment.startOffset, TB:34, DEF:74, TB:2235-2237), and the row scrolls.
//
// The indicator is at the bottom of the bar (tab_indicator.dart:73-81). Primary tabs have it
// below the label, as wide as the label and at least 24, 3 high with its upper corners
// rounded by 3 (TB:35, 1704-1731, DEF:76-81); secondary ones below the whole tab, 2 high
// (DEF:155). A new currentIndex, by a tap or from the app, moves it in 300 ms along
// Curves.ease (constants.dart:51, tab_controller.dart:272-274), and the colors of the two
// labels change with it. The primary indicator stretches on its way, its front end ahead of the
// other; the secondary one goes evenly over the tabs between (TB:1797-1800). An index that
// changes again on the way goes on from where it is. Nothing moves when the bar is made, and
// when tabs join or leave the bar is at its index at once, whether the index changed with
// them or not. See tabmotion.h and tabstrip.h.
//
// The divider is a line of 1 below the whole bar, behind the indicator, and does not scroll
// (DEF:21-25, TB:669-676, 2262-2277).
//
// Scrolling: a new currentIndex rolls the row to the chosen tab in 300 ms along Curves.ease
// (TB:1924-1928). As in the source, the tab then rests 52 beyond the middle of the bar unless
// an end stops it, since the source leaves the 52 before the first tab out of its
// arithmetic (TB:1892-1908). A bar that is made shows its chosen tab at once (TB:888-892),
// and a tab that gets the focus from the keyboard comes into view.
// contentItem is the ListView that scrolls. A scroller of the app's can take it over as any
// other Flickable: it sets interactive to false and writes contentX, between
// originX - leftMargin and originX + contentWidth + rightMargin - width. Whoever else writes
// contentX, or drags the row, ends the roll. The view's own currentIndex is not used.
//
// Keyboard: every tab is a focus stop. Space, Return and Enter choose it; the left and right
// arrow keys give the focus to the tab beside it and choose nothing, as in the source (flutter
// 3.47.9: widgets/app.dart:1277-1282). Beyond the last tab the source's go on to what lies
// there; here the key stays unused.
//
// Parts, read-only, for measuring and tests: indicatorItem, the indicator as drawn (null
// without a chosen tab), dividerItem, and those of the tabs (TabButton.qml). There is no
// background: the source's bar is transparent (TB:2283-2284).
//
// Known deviations from the source: position: TabBar.Footer does not move the indicator to
// the top, as Qt's other styles do, for the source has it at the bottom always. The row does
// not go beyond its ends when it is dragged on iOS. The stretched ends of the indicator are
// those of the source also where it jumps, when the index changes on the way.
//
// Not ported: TabBarView (pages that are swiped, with the indicator following the finger; what
// is drawn is a function of the place between two tabs already, TabPosition in tabmotion.h),
// indicators of an app's own, tabAlignment other than the defaults, the padding arguments and
// the theme (TabBarTheme).
T.TabBar {
    id: control

    // The source's two constructors (TB:1055, 1116)
    enum Variant {
        Primary,
        Secondary
    }

    property int variant: TabBar.Primary

    // Whether the tabs have their own widths and scroll (isScrollable, TB:1173)
    property bool scrollable: false

    // The parts, for measuring and tests
    readonly property Item indicatorItem: strip.indicatorShown ? indicator : null
    readonly property Item dividerItem: divider

    // What the bar and its tabs tell each other. Not for apps.
    readonly property alias strip: strip

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, contentWidth + (control.scrollable ? 52 : 0) + leftPadding + rightPadding)
    // without tabs 46 and the weight of 2 (TB:2059-2064)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, (control.count > 0 ? contentHeight : 48) + topPadding + bottomPadding)

    contentItem: ListView {
        id: view

        model: control.contentModel
        // Not the bar's: the view would go to it by itself
        currentIndex: -1
        highlightFollowsCurrentItem: false
        // The arrow keys move the focus and not the chosen tab
        keyNavigationEnabled: false
        spacing: control.spacing
        orientation: ListView.Horizontal
        LayoutMirroring.enabled: control.mirrored
        // Every tab is there always, so that the width of the row is measured and not
        // estimated. They are the app's items in any case.
        displayMarginBeginning: 1000000
        displayMarginEnd: 1000000
        // TabAlignment.startOffset (TB:34, 2235-2237)
        leftMargin: control.scrollable && !control.mirrored ? 52 : 0
        rightMargin: control.scrollable && control.mirrored ? 52 : 0
        // The source clips what scrolls only (flutter 3.47.9:
        // widgets/single_child_scroll_view.dart:159)
        clip: control.scrollable
        interactive: control.scrollable
        boundsBehavior: Flickable.StopAtBounds
        // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
        acceptedButtons: Qt.NoButton

        TabStrip {
            id: strip

            // It scrolls with the tabs (a child of a ListView does not by itself) and is over
            // them: their ink is below both lines (TB:2208-2215, 2283)
            parent: view.contentItem
            z: 2
            bar: control
            view: view
            currentIndex: control.currentIndex
            secondary: control.variant === TabBar.Secondary
            scrollable: control.scrollable
            mirrored: control.mirrored
            // Read together: hovered is told before the point of a mouse that comes in
            mouse: sensor.hovered ? sensor.point.position : Qt.point(-1, -1)

            // The hover of a mouse, never that of a finger, for all tabs
            HoverSensor {
                id: sensor

                target: control
            }

            // TB:669-676, 468-472
            Rectangle {
                id: divider

                x: view.contentX
                y: view.contentY + view.height - divider.height
                width: view.width
                height: 1 // DEF:25
                color: control.Theme.colorScheme.outlineVariant // DEF:21
            }

            Rectangle {
                id: indicator

                readonly property bool rounded: control.variant !== TabBar.Secondary

                x: strip.indicatorX
                y: view.contentY + view.height - indicator.height
                width: strip.indicatorWidth
                height: indicator.rounded ? 3 : 2 // DEF:76-81, 155
                topLeftRadius: indicator.rounded ? 3 : 0 // TB:1715-1720
                topRightRadius: indicator.rounded ? 3 : 0
                color: control.Theme.colorScheme.primary // DEF:28, 107
                visible: strip.indicatorShown
                // The source's paints are antialiased (flutter 3.47.9:
                // engine/src/flutter/lib/ui/painting.dart:1381-1387)
                antialiasing: true
            }
        }
    }
}
