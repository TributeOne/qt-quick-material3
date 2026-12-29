// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its TabBarView (tabs.dart:2308).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The pages of a TabBar, side by side: a finger swipes them, and the bar goes with it.
//
//     TabBar {
//         id: tabs
//         width: parent.width
//         TabButton { text: qsTr("Artists") }
//         TabButton { text: qsTr("Albums") }
//     }
//
//     TabBarView {
//         bar: tabs
//         width: parent.width
//         height: 400
//
//         ArtistList { }
//         Loader {
//             active: TabPage.needed
//             asynchronous: true
//             sourceComponent: AlbumList { }
//         }
//     }
//
// Each child is the page of the tab at its place, or each item of a Repeater; they may join and
// leave with the tabs. The view has no size of its own. It gives its pages their size, their place
// and their `visible`: an app binds none of them. Only what can be seen is visible, so never more
// than two pages, and what is not seen takes no finger and no focus and is not there for
// assistive technology. A page that goes out of sight with the focus in it loses it, and with it
// the on-screen keyboard.
//
// TabPage.needed on a page tells when it is time to make what is costly in it: as it comes into
// view, or before that, while nothing moves. See tabpages.h. Nothing is taken down by itself.
// While the page that holds the view is still coming in itself an app may want to wait longer
// than the 500 ms the view does: `active: TabPage.needed && ready`.
//
// The references TB below are tabs.dart.
//
// A finger (TB:2551-2594): while it drags the pages the bar shows the place between two tabs,
// with its indicator, the colors of its labels and, where it scrolls, its row. currentIndex is
// another one as the pages have gone further than one tab, and as they rest. On pages that are on
// their way a finger holds pages and bar where they are, but on the way to a chosen tab one on
// the page they go to, which hears it as resting pages do.
//
// A new currentIndex (TB:2476-2549), by a tap on a tab or from the app, takes the pages there in
// 300 ms along Curves.ease, with the bar and on its clock. To a tab that is not beside, only one
// page passes: the one shown takes the place beside the goal for that time. When tabs join or
// leave, the pages are at the index at once, like the bar. The first showing has no way.
//
// Who moves the pages under the finger: flickable, a Flickable that stops at both ends. By itself
// it has Qt's drag, and goes on to a whole page when the finger has left: to the nearest one, or
// to the next one in the direction of a quick finger. An app whose scroller moves it instead sets
// its interactive to false, writes contentX and binds both of these:
//
// - dragging: whether a finger drags the pages now
// - moving: whether they move, under the finger or on to a whole page
//
// It lets go as pagesTaken() is emitted: an index was chosen while it still moved the pages.
// docs/components.md has the example for a scroller that is known. A mouse drags nothing, as in the
// source; a trackpad does.
//
// Known deviations from the source: on the way to a chosen tab the page the pages go to hears a
// finger and a mouse at once, and they go on; what is on the page they leave hears neither, and a
// finger there holds them. The source's pages ignore every pointer on that way
// (DrivenScrollActivity.shouldIgnorePointer, flutter: widgets/scroll_activity.dart), so a tap right
// after a tap on a tab is lost; qt-native-extras' PageScroller has the same rule. A finger that
// takes them on the way to a tab not beside takes the bar along at once, and its indicator jumps to
// the place of the pages; the source's goes on to its end first. An index the app sets while a
// finger drags is given up. In a plain Flickable the pages come to rest along Curves.easeOutCubic
// in 300 ms and not with a spring. A page's role for assistive technology, tabPanel in the source
// (TB:2471), is one Qt does not have.
//
// Not ported: viewportFraction, physics, dragStartBehavior, clipBehavior (the pages are clipped),
// TabController, TabPageSelector.
TabPages {
    id: control

    property TabBar bar

    // The pages, its children
    default property alias pages: row.data
    // What scrolls
    readonly property Flickable flickable: view

    strip: control.bar?.strip ?? null
    view: view
    row: row
    mirrored: control.LayoutMirroring.enabled
    macOS: control.Theme.platform === Theme.MacOS
    iOS: control.Theme.platform === Theme.IOS

    Flickable {
        id: view

        anchors.fill: parent
        clip: true
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        // It comes to rest on a page (tabpages.h) and does not run on
        maximumFlickVelocity: 0
        // A mouse does not drag (flutter 3.47.9: widgets/scroll_configuration.dart:29-38, 120)
        acceptedButtons: Qt.NoButton

        Item {
            id: row
        }
    }
}
