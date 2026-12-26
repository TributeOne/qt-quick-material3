// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RefreshProgressIndicator
// (progress_indicator.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Shapes
import QtQuick.Templates as T
import Material3

// The circle of RefreshIndicator, and nothing an app uses: it may change with it at any time.
//
// A surface of 41 with a shadow, with a margin of 4 around it, and on it an arc of 17 across
// with an arrow head. While the list is pulled the arc grows and turns with the value;
// indeterminate, it goes on from there as the arc of CircularProgressIndicator, without the
// head. A line without a file name is one of progress_indicator.dart.
//
// The alpha of the color is that of the arc with its head as one picture (:1472-1503). The head lies
// over the end of the arc, and an alpha for each would show that, so both are drawn in the color
// that the picture has on the surface, which needs no layer.
T.ProgressBar {
    id: control

    property color color: control.Theme.colorScheme.primary
    property color backgroundColor: control.Theme.colorScheme.surface
    property real elevation: 2
    property real strokeWidth: 2.5

    // the margin (:1353) around the circle (:1386)
    implicitWidth: 49
    implicitHeight: 49
    topInset: 4
    leftInset: 4
    rightInset: 4
    bottomInset: 4

    // As in CircularProgressIndicator.qml
    Accessible.role: control.indeterminate ? Accessible.Indicator : Accessible.ProgressBar

    background: Rectangle {
        radius: width / 2
        color: control.backgroundColor

        ElevationShadow {
            anchors.fill: parent
            z: -1
            color: control.Theme.colorScheme.shadow
            elevation: control.elevation
            radius: parent.width / 2
        }
    }

    Shape {
        id: shape

        readonly property color arcColor: Qt.tint(control.backgroundColor, control.color)

        x: control.leftInset
        y: control.topInset
        width: control.width - control.leftInset - control.rightInset
        height: control.height - control.topInset - control.bottomInset
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: "transparent"
            strokeColor: shape.arcColor
            strokeWidth: control.strokeWidth
            // the painter has no value and no cap of its own (:1506-1515, 768-771)
            capStyle: ShapePath.SquareCap

            PathAngleArc {
                centerX: shape.width / 2
                centerY: shape.height / 2
                radiusX: motion.radius
                radiusY: motion.radius
                startAngle: motion.startAngle
                sweepAngle: motion.sweepAngle
            }
        }

        ShapePath {
            fillColor: shape.arcColor
            strokeColor: "transparent"
            strokeWidth: -1

            PathPolyline {
                path: motion.arrowHead
            }
        }
    }

    RefreshCircleMotion {
        id: motion

        indeterminate: control.indeterminate
        position: control.position
        size: shape.width
        strokeWidth: control.strokeWidth
    }

    // As in CircularProgressIndicator.qml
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
