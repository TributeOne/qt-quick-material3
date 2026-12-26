// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the widget LoadingIndicator (loading_indicator.dart)
// with its defaults of Material 3 Expressive
// (generated/loading_indicator_defaults_m3e.g.dart). That file is itself a port of the
// loading indicator of Material's library for Jetpack Compose (LoadingIndicator.kt, The
// Android Open Source Project, Apache License 2.0), as it says.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// A shape that morphs from one shape of Material 3 Expressive to the next while it turns, to
// show a short wait, or, with a value, a shape that morphs and turns as the value grows. The
// value, its range and indeterminate are those of Qt's ProgressBar; the source's "value:
// null" is indeterminate.
//
//     LoadingIndicator {
//         indeterminate: true
//     }
//
// The indicator is 48 by 48 unless it is given a size, and the active indicator, the shape,
// takes 38 of the 48 of its shorter side, in its middle. contained puts a container below
// the shape, a circle at that size.
//
// Indeterminate, it morphs to the next of its shapes every 650 ms, by a spring that goes a
// little beyond the shape and comes back, with a quarter turn for each morph, and turns once
// in 4666 ms besides (loading_indicator.dart:33, 37, 46-52). The animation begins when the
// indicator becomes indeterminate, and runs only while the indicator is indeterminate and
// visible, also when it is disabled; after that it goes on from where it was. With a value
// it morphs from its first shape to its last and turns half a turn against the clock over
// the range (loading_indicator.dart:313-326). When it becomes indeterminate, or is given
// other shapes, it begins with the first shape at the turn it was drawn at
// (loading_indicator.dart:410-417).
//
// The source has one set of defaults for it, those of Material 3 Expressive, whatever the
// variant of the theme (loading_indicator.dart:513-515): it is the same with both values of
// Theme.styleVariant.
//
// For assistive technology the indicator is a progress bar with its value; indeterminate,
// it is an indicator without a value. What the source takes as semanticsLabel is
// Accessible.name. It takes no input and no focus.
//
// Not ported: constraints (the indicator has the size it is given), containerShape (the
// container is the background, which an app may replace), shapes that are not of
// MaterialShapes, and the component theme LoadingIndicatorTheme.
T.ProgressBar {
    id: control

    // Whether the shape lies on a container: the source's LoadingIndicator.contained
    // (loading_indicator.dart:148-157)
    property bool contained: false

    // The color of the shape: primary, on a container onPrimaryContainer
    // (generated/loading_indicator_defaults_m3e.g.dart:17, 35)
    property color color: control.contained ? control.Theme.colorScheme.onPrimaryContainer : control.Theme.colorScheme.primary

    // The color of the container: primaryContainer
    // (generated/loading_indicator_defaults_m3e.g.dart:38)
    property color containerColor: control.Theme.colorScheme.primaryContainer

    // The shapes to morph between, as values of MaterialShapes, at least two. None, the
    // default: indeterminate the soft burst, the cookie of nine sides, the pentagon, the
    // pill, the sunny, the cookie of four sides and the oval; with a value from the circle to
    // the soft burst (loading_indicator.dart:244-270).
    property list<int> polygons

    // For measuring and tests: the box of the active indicator, the square in the middle
    // that the shape is drawn in, 38 of the 48 of the shorter side
    // (generated/loading_indicator_defaults_m3e.g.dart:24)
    readonly property Item indicatorItem: indicator

    // BoxConstraints(minWidth: 48.0, minHeight: 48.0)
    // (generated/loading_indicator_defaults_m3e.g.dart:20, 41)
    implicitWidth: 48
    implicitHeight: 48

    // The source's role is progressBar with a value and loadingSpinner without one
    // (loading_indicator.dart:544). As in CircularProgressIndicator.qml: Qt has no spinner,
    // and Indicator is a role without a value.
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    // The container: a StadiumBorder in containerColor, only of a contained indicator
    // (loading_indicator.dart:528-536, generated/loading_indicator_defaults_m3e.g.dart:29)
    background: Rectangle {
        visible: control.contained
        radius: Math.min(width, height) / 2
        color: control.containerColor
    }

    Item {
        id: indicator

        x: (control.width - width) / 2
        y: (control.height - height) / 2
        width: motion.indicatorExtent
        height: motion.indicatorExtent

        // The shape, turned around the middle (loading_indicator.dart:594-600)
        Shape {
            anchors.fill: parent
            rotation: motion.rotation
            // The renderer that draws curves as curves, with antialiased edges
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                fillColor: control.color
                // What the outline winds around, also where it lies over itself: the
                // source's Path fills by PathFillType.nonZero, its default (flutter 3.47.9:
                // engine/src/flutter/lib/ui/painting.dart:2785), and the painter sets no
                // other (loading_indicator.dart:588-600)
                fillRule: ShapePath.WindingFill
                strokeColor: "transparent"
                strokeWidth: -1

                PathSvg {
                    path: motion.path
                }
            }
        }
    }

    LoadingIndicatorMotion {
        id: motion

        indeterminate: control.indeterminate
        // (value - from) / (to - from), within 0..1: the source's value, clamped
        // (loading_indicator.dart:285)
        position: control.position
        polygons: control.polygons
        // loading_indicator.dart:587
        extent: Math.min(control.width, control.height)
    }

    // The clock of the shape: an animation of the scene, so that it runs with the frames and
    // with whatever drives the scene's animations. It only has to go on: the indicator
    // counts its own time from it (loadingindicatormotion.h).
    NumberAnimation {
        target: motion
        property: "clock"
        from: 0
        to: motion.cycle
        duration: motion.cycle
        loops: Animation.Infinite
        running: control.indeterminate && control.visible
    }
}
