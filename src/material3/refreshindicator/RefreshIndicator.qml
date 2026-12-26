// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RefreshIndicator (refresh_indicator.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound

import QtQuick
import Material3

// Pull to refresh: a list that is pulled down at its start brings a circle with it, and loads
// anew when it is let go far enough.
//
//     ListView {
//         id: list
//         anchors.fill: parent
//     }
//
//     RefreshIndicator {
//         anchors.fill: list
//         target: list
//         onRefresh: model.reload()      // and refreshIndicator.finish() once that is done
//     }
//
// It lies over the list and takes no press. target is the Flickable.
//
// refresh() asks the app to load anew; the circle turns until the app calls finish(), which it
// may do at once. show() lets the circle come without a finger and asks for the refresh too.
// finish() has no effect while nothing is refreshed, also during the 150 ms before refresh().
//
// A line without a file name below is one of refresh_indicator.dart.
//
// The pull (:459-589): it begins only when the list is at its start as the finger begins to
// drag it, and while no circle is there. The circle has its whole way when the list has been
// pulled by a quarter of its height, and is armed at two thirds of that. Let go then, it goes to
// its place in 150 ms and turns; let go before, it goes back in 200 ms. finish() lets it shrink
// in 200 ms. status tells which of these it is: RefreshIndicator.None, Drag, Armed, Snap,
// Refresh, Done or Canceled.
//
// The look (:699-778): the circle comes from the upper edge, edgeOffset below that of the list,
// and is cut off there; its place is displacement below it. color is the arc's, which comes to its
// full opacity as the circle is armed, backgroundColor the surface's.
//
// Where the pull comes from: with a plain Flickable dragging, dragDistance and scrolling are read
// from it, so it must be one that goes past its start under a finger (boundsBehavior), also where
// its content fits. An app whose scroller writes contentY itself binds all three:
//
// - dragging: whether a finger drags the list now. It turns true before the list moves.
// - dragDistance: how far the list went down since then, with what the edge took from it, 0 as
//   dragging turns true. After the finger has left it goes on until scrolling is false.
// - scrolling: whether the list moves, under the finger or by itself.
//
// Such a scroller may stretch the list at its start only while allowsStretch is true: not before
// the circle is armed (:542-551). docs/components.md has the example for one that is known.
//
// Assistive technology: the circle is a progress bar named semanticsLabel. Neither the source nor
// this file gives it a way to refresh: an app that wants one offers a button that calls show().
//
// Parts: indicatorItem, the circle with its margin of 4, null while there is nothing to see of
// it. share (0 to 1, two thirds at its place) and circleScale are what it is drawn from, for
// measuring.
//
// Known deviations from the source: show() while the circle shrinks brings it back whole; the
// source's shrinks on and the refresh runs unseen. With a plain Flickable dragDistance is the way
// of its content, which is half of the finger's, so the finger goes further on Android.
//
// Not ported: RefreshIndicator.noSpinner and adaptive, triggerMode anywhere, lists that go
// upwards, notificationPredicate, onStatusChange (statusChanged() is it), semanticsValue and the
// theme (ProgressIndicatorTheme).
RefreshPull {
    id: control

    // How far below the edge the circle comes to its place (:207)
    property real displacement: 40
    // Where the edge is that it comes from (:208)
    property real edgeOffset: 0
    property color color: control.Theme.colorScheme.primary
    // canvasColor (theme_data.dart:548)
    property color backgroundColor: control.Theme.colorScheme.surface
    property real strokeWidth: 2.5 // progress_indicator.dart:1368
    property real elevation: 2 // :217
    // material_localizations.dart:1304
    property string semanticsLabel: qsTr("Refresh")

    // The part, for measuring and tests
    readonly property Item indicatorItem: (loader.item as Item)?.children[0] ?? null

    Loader {
        id: loader

        // made when there is something to see: every scroll that begins at the start of the list is
        // a Drag, also one that goes the other way
        active: control.status !== RefreshIndicator.None && control.share > 0

        // The SizeTransition (:708-716): its child at the lower edge of a box that has one and a
        // half times the child's height at the end of the pull (:397-400), clipped
        sourceComponent: Item {
            id: box

            y: control.edgeOffset
            width: control.width
            height: (control.displacement + circle.height) * 1.5 * control.share
            clip: true

            RefreshProgressIndicator {
                id: circle

                readonly property bool turns: control.status === RefreshIndicator.Refresh || control.status === RefreshIndicator.Done

                x: (box.width - circle.width) / 2
                y: box.height - circle.height
                scale: control.circleScale
                Accessible.name: control.semanticsLabel
                indeterminate: circle.turns
                value: 0.75 * control.share // :395
                // It has its opacity as it is armed (:450-456)
                color: Qt.rgba(control.color.r, control.color.g, control.color.b, control.color.a * Math.min(control.share * 1.5, 1))
                backgroundColor: control.backgroundColor
                elevation: control.elevation
                strokeWidth: control.strokeWidth
            }
        }
    }
}
