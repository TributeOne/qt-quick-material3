// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the widget CircularProgressIndicator
// (progress_indicator.dart) with its Material 3 defaults of 2023.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// An arc of a circle that shows how far something has come, or, indeterminate, an arc that
// grows, shrinks and turns to show that something is going on. The value, its range and
// indeterminate are those of Qt's ProgressBar; the source's "value: null" is indeterminate.
//
//     CircularProgressIndicator {
//         indeterminate: true
//     }
//
// The indicator is 36 by 36 unless it is given a size. With the default strokeAlign the
// stroke lies on the edge of that box, half inside and half outside: the drawn circle is
// 40 across. In a box that is not square the arc is a part of an ellipse.
//
// Indeterminate, the arc's two ends run a cycle of 1333 ms while the arc turns once in
// 2222 ms (progress_indicator.dart:28, 1089-1101). The animation begins when the indicator
// is created or becomes indeterminate, and runs only while the indicator is indeterminate
// and visible.
//
// For assistive technology the indicator is a progress bar with its value; indeterminate,
// it is an indicator without a value. It takes no input and no focus.
//
// The look is the source's of 2023, its default (progress_indicator.dart:1162). Not
// ported: the look of 2024 with the track gap, the constructor adaptive, valueColor,
// controller, constraints and padding.
T.ProgressBar {
    id: control

    // The ends of the stroke; the source's StrokeCap (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:1090)
    enum StrokeCap {
        Butt,
        Round,
        Square
    }

    // The color of the arc: primary (progress_indicator.dart:1575)
    property color color: control.Theme.colorScheme.primary

    // The color of the track, the full circle below the arc. None by default, and so no
    // track: the defaults of 2023 name none (progress_indicator.dart:1567-1585, 738).
    property color backgroundColor: "transparent"

    // progress_indicator.dart:1578
    property real strokeWidth: 4

    // Where the stroke lies on the edge of the box: -1 inside of it, 0 half inside and
    // half outside, 1 outside (progress_indicator.dart:1056, 1065, 1070), and anything
    // between. The center by default (progress_indicator.dart:1581).
    property real strokeAlign: 0

    // The ends of the arc. Unless it is set: square while indeterminate, butt with a value
    // (progress_indicator.dart:768-775).
    property int strokeCap: control.indeterminate ? CircularProgressIndicator.Square : CircularProgressIndicator.Butt

    // For measuring and tests: the square around the full circle with its stroke, whatever
    // part of the circle is drawn. With the defaults it reaches 2 beyond the indicator on
    // every side.
    readonly property Item indicatorItem: shape

    // BoxConstraints(minWidth: 36.0, minHeight: 36.0) (progress_indicator.dart:1584)
    implicitWidth: 36
    implicitHeight: 36

    // The source's role is progressBar with a value, and loadingSpinner without one when
    // there is no value (progress_indicator.dart:148-162). Qt gives its ProgressBar the
    // role ProgressBar, which carries a value, in both cases; Indicator is a role
    // without one (doc.qt.io/qt-6/qaccessible.html#Role-enum).
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    // The box of the arc is the indicator's, moved in by strokeOffset on every side
    // (progress_indicator.dart:733-735, 780); half of the stroke lies outside of that.
    Shape {
        id: shape

        // strokeWidth / 2 * -strokeAlign (progress_indicator.dart:733)
        readonly property real strokeOffset: control.strokeWidth / 2 * -control.strokeAlign
        readonly property real radiusX: (shape.width - control.strokeWidth) / 2
        readonly property real radiusY: (shape.height - control.strokeWidth) / 2
        readonly property int capStyle: control.strokeCap === CircularProgressIndicator.Round ? ShapePath.RoundCap : control.strokeCap === CircularProgressIndicator.Square ? ShapePath.SquareCap : ShapePath.FlatCap

        x: shape.strokeOffset - control.strokeWidth / 2
        y: shape.strokeOffset - control.strokeWidth / 2
        width: control.width - 2 * shape.strokeOffset + control.strokeWidth
        height: control.height - 2 * shape.strokeOffset + control.strokeWidth
        // The renderer that draws curves as curves, with antialiased edges, as the
        // source's arc is drawn
        preferredRendererType: Shape.CurveRenderer

        // The track (progress_indicator.dart:738-765): the full circle. The source draws
        // it 0.001 short of full and closes that with a round cap.
        ShapePath {
            fillColor: "transparent"
            strokeColor: control.backgroundColor
            strokeWidth: control.strokeWidth
            capStyle: ShapePath.FlatCap

            PathAngleArc {
                centerX: shape.width / 2
                centerY: shape.height / 2
                radiusX: shape.radiusX
                radiusY: shape.radiusY
                startAngle: 0
                sweepAngle: 360
            }
        }

        // The arc (progress_indicator.dart:726-729, 780). Nothing at the value 0, where
        // the source's arc has no length and no caps.
        ShapePath {
            fillColor: "transparent"
            strokeColor: motion.sweepAngle > 0 ? control.color : "transparent"
            strokeWidth: control.strokeWidth
            capStyle: shape.capStyle

            PathAngleArc {
                centerX: shape.width / 2
                centerY: shape.height / 2
                radiusX: shape.radiusX
                radiusY: shape.radiusY
                startAngle: motion.startAngle
                sweepAngle: motion.sweepAngle
            }
        }
    }

    CircularProgressMotion {
        id: motion

        indeterminate: control.indeterminate
        // (value - from) / (to - from), within 0..1: the source's value, clamped
        // (progress_indicator.dart:699-700)
        position: control.position
    }

    // The clock of the arc: an animation of the scene, so that it runs with the frames and
    // with whatever drives the scene's animations. It counts the milliseconds of the
    // source's controller, 1333 * 2222, after which the arc is where it began, and begins
    // again (progress_indicator.dart:28, 1133-1139).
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
