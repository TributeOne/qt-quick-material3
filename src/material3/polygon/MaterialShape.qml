// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its MaterialShapeBorder (material_shape_border.dart)
// as the shape of a ShapeDecoration with a color.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Shapes
import Material3

// A shape of Material 3 Expressive, filled with a color, in the box of the item: what the
// source draws for a ShapeDecoration with a color and a MaterialShapeBorder.
//
//     MaterialShape {
//         width: 48
//         height: 48
//         shape: MaterialShapes.Cookie9Sided
//         color: Theme.colorScheme.primaryContainer
//     }
//
// The shape is drawn as a square of the shorter side in the middle of the item; squash, from
// 0 to 1, gives it that much of the item's own sides (material_shape_border.dart:41-57).
//
// With an endShape the item is on the way between two shapes, at progress: 0 the shape, 1
// the end shape, and beyond both what the morph gives there. This is what the source's
// border is between two borders (material_shape_border.dart:93-108); an app animates
// progress as it likes.
//
// It has the size it is given and none of its own, takes no input and tells assistive
// technology nothing. Not ported: the side of the border, a stroke along the outline.
Item {
    id: root

    // The shape, a value of MaterialShapes (material_shape_border.dart:39)
    property int shape: MaterialShapes.Circle
    // The shape at the progress 1; the shape itself unless it is set
    property int endShape: root.shape
    property real progress: 0
    // material_shape_border.dart:30, 57
    property real squash: 0
    // The color it is filled with. The source's border has none: the decoration has it.
    required property color color

    Shape {
        anchors.fill: parent
        // The renderer that draws curves as curves, with antialiased edges
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: root.color
            // What the outline winds around, also where it lies over itself: the source's
            // Path fills by PathFillType.nonZero, its default (flutter 3.47.9:
            // engine/src/flutter/lib/ui/painting.dart:2785), and neither the shapes nor the
            // border set another (shapes/cubic.dart:442-512)
            fillRule: ShapePath.WindingFill
            strokeColor: "transparent"
            strokeWidth: -1

            PathSvg {
                path: source.path
            }
        }
    }

    MaterialShapePath {
        id: source

        shape: root.shape
        endShape: root.endShape
        progress: root.progress
        squash: root.squash
        width: root.width
        height: root.height
    }
}
