// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages), the Flutter framework 3.47.9
// (https://github.com/flutter/flutter) and Skia at the revision 8df24be6 the framework's
// engine is built with (https://skia.googlesource.com/skia): the outline that StadiumBorder
// and OutlineInputBorder paint, as Skia draws it (outlinecoverage.h).
// Copyright 2013 and 2014 The Flutter Authors. Copyright 2006 and 2008 The Android Open
// Source Project (Skia). Used under the BSD 3-Clause License, see THIRD_PARTY_NOTICES.md.
// The Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The outline of a rounded rectangle: a stroke along the inside of the item's box, without
// a fill. An outlined control puts it over its fill and below its state layer:
//
//     Outline {
//         anchors.fill: parent
//         radius: 4
//         strokeWidth: control.activeFocus ? 2 : 1
//         color: control.activeFocus ? Theme.colorScheme.primary : Theme.colorScheme.outline
//         // the label's place in the top edge
//         gapStart: 12
//         gapExtent: 38.861
//     }
//
// How the source paints it: StadiumBorder.paint (flutter: painting/stadium_border.dart:116)
// and OutlineInputBorder.paint (input_border.dart:552-555) stroke a rounded rectangle at the
// center line of the stroke, which lies half the width inside the box, so that the stroke
// fills the box's edge; with a gap, OutlineInputBorder strokes a path of lines and arcs
// along the same line, whose ends at the gap are straight (input_border.dart:437-528,
// 556-567). The outlined buttons (StadiumBorder, outlined_button_defaults_m3.g.dart:112-113,
// outlined_icon_button_defaults_m3.g.dart:118-119) and the outlined text field are both
// painted that way, and both show the same corners in the reference pictures. (The source's
// RoundedRectangleBorder.paint fills the ring between two rounded rectangles instead,
// flutter: painting/rounded_rectangle_border.dart:132-136; it is not what this draws.)
// Skia strokes such a corner wider than the geometry along the diagonal: this draws what
// Skia draws, see outlinecoverage.h. Straight edges are exact.
//
// - radius and the four corner radii are the OUTER radii, those of the item's box; the
//   stroke's center line has them less half the stroke width. The text field's border of
//   radius 4 at its center line minus half the stroke is radius: 4 here.
// - The stroke lies entirely inside the item's box, at any width; it is limited to half of
//   the item's shorter side.
// - The gap runs from gapStart to gapStart + gapExtent, in the item's units from its left
//   edge, with straight antialiased ends at any fractional position. It is limited to the
//   straight part of the top edge, between topLeftRadius and the width less topRightRadius,
//   where the source lets it reach into a corner (input_border.dart:472-506). A gapExtent of
//   0 is no gap. Where the gap starts and how it animates is for the control to say.
// - The picture is computed in pixels of the screen, so it is the source's at every pixel
//   ratio, for a box at any fractional place.
//
// Nothing is drawn when strokeWidth is 0 or the color is transparent; the item then has no
// draw call. Known deviations from the source: a width of 0 is a hairline of one device
// pixel in the source (BorderSide.toPaint passes the width on as the paint's strokeWidth,
// flutter: painting/borders.dart:224-229, and Skia draws a stroke of width 0 as a hairline)
// and nothing here. The deviations of the corner's model from Skia are listed in outlinecoverage.cpp; a
// rotated or scaled item is covered as if it were not.
Item {
    id: root

    // The color of the stroke: the color scheme's outline by default. Translucent and
    // animated colors are drawn as they are.
    property color color: root.Theme.colorScheme.outline

    // The width of the stroke, in the item's units, fractional and animatable (BorderSide.width,
    // 1 by default, flutter: painting/borders.dart:71)
    property real strokeWidth: 1

    // The outer corner radii, as those of Rectangle: a corner without a radius of its own
    // has radius. Radii that are too long for the item are scaled down together, which makes
    // Shapes.full a stadium.
    property real radius: 0
    property real topLeftRadius: root.radius
    property real topRightRadius: root.radius
    property real bottomLeftRadius: root.radius
    property real bottomRightRadius: root.radius

    // The gap in the top edge, from the item's left edge, in the item's units
    property real gapStart: 0
    property real gapExtent: 0

    OutlineShape {
        id: shape

        size: Qt.size(root.width, root.height)
        devicePixelRatio: root.Screen.devicePixelRatio
        strokeWidth: root.strokeWidth
        topLeftRadius: root.topLeftRadius
        topRightRadius: root.topRightRadius
        bottomLeftRadius: root.bottomLeftRadius
        bottomRightRadius: root.bottomRightRadius
        gapStart: root.gapStart
        gapExtent: root.gapExtent
    }

    ShaderEffect {
        id: effect

        // in the item's units: one of them reaches over every pixel the box's edge cuts
        readonly property real margin: 1
        readonly property color strokeColor: root.color
        readonly property size effectSize: Qt.size(effect.width * shape.devicePixelRatio, effect.height * shape.devicePixelRatio)
        readonly property vector2d itemOrigin: Qt.vector2d(effect.margin * shape.devicePixelRatio, effect.margin * shape.devicePixelRatio)
        readonly property size boxSize: shape.boxSize
        readonly property vector4d cornerRadii: shape.cornerRadii
        readonly property vector4d strokeAndGap: shape.strokeAndGap

        anchors.fill: parent
        anchors.margins: -effect.margin
        visible: shape.drawn && root.color.a > 0
        fragmentShader: "qrc:/qt/qml/Material3/outline/outline.frag.qsb"
    }
}
