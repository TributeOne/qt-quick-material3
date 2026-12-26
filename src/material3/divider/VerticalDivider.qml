// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the widget VerticalDivider (divider.dart) with its
// Material 3 defaults (generated/divider_defaults_m3.g.dart), and how the Flutter framework
// 3.47.9 (https://github.com/flutter/flutter) paints the border the widget is made of
// (painting/box_border.dart, painting/borders.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A thin vertical line with room to its left and right. The item is as wide as the room
// the divider takes, 16 unless it is given a width (the source's argument width), and the
// line lies in the middle of it. It has no height of its own beyond its indents: give it
// one, with anchors or a layout.
//
//     VerticalDivider {
//         anchors.top: parent.top
//         anchors.bottom: parent.bottom
//         indent: 8
//     }
//
// A thickness of 0 is a hairline: one pixel of the screen, whatever its pixel ratio.
//
// For assistive technology the divider is a separator. It takes no input and no focus.
Item {
    id: root

    // The width of the line. 1.0 in Material 3 (generated/divider_defaults_m3.g.dart:12).
    // With 0 the line is one pixel of the screen (divider.dart:308-309; flutter:
    // painting/borders.dart:113-114).
    property real thickness: 1

    // The room above the line and below it (divider.dart:365). Both 0
    // (generated/divider_defaults_m3.g.dart:12).
    property real indent: 0
    property real endIndent: 0

    // generated/divider_defaults_m3.g.dart:17
    property color color: root.Theme.colorScheme.outlineVariant

    // The radius of the line's corners; the source's radius with the same value for every
    // corner (divider.dart:346, 367). None by default: the defaults name none
    // (generated/divider_defaults_m3.g.dart:12). A radius that is too long for the line is
    // shortened to half of its thickness, as the source's rounded rectangle does it
    // (flutter 3.47.9: engine/src/flutter/lib/ui/geometry.dart:1378-1383). A hairline has
    // no radius (flutter: painting/box_border.dart:683-688, 741).
    property real radius: 0

    // For measuring and tests: the painted line, exactly its box.
    readonly property Item lineItem: line

    // The source's width, DividerThemeData.space (divider.dart:355, 361;
    // generated/divider_defaults_m3.g.dart:12)
    implicitWidth: 16
    // The two indents: the least the box needs (divider.dart:365)
    implicitHeight: root.indent + root.endIndent

    // The source gives its divider no semantics. Qt has a role for "an object that divides
    // space into two regions" (doc.qt.io/qt-6/qaccessible.html#Role-enum), which the
    // separators of Qt Quick Controls carry. Not focusable, as every item is unless it
    // says so.
    Accessible.role: Accessible.Separator

    Rectangle {
        id: line

        // BorderSide(width: 0.0) is a hairline, painted as a line of the width 0
        // (divider.dart:369; flutter: painting/borders.dart:956-965), which the engine
        // draws one pixel of the screen thick.
        readonly property bool hairline: root.thickness <= 0

        // Center (divider.dart:362), between pixels too: a line of 1 in a room of 16
        // begins at 7.5.
        x: (root.width - line.width) / 2
        // margin: EdgeInsetsDirectional.only(top: indent, bottom: endIndent)
        // (divider.dart:365)
        y: root.indent
        // Container(width: thickness) (divider.dart:364). Its one border, at the left and
        // as wide as the box (divider.dart:368-370), fills the box: without a radius as a
        // filled path (flutter: painting/borders.dart:952-965), with one as the rounded
        // box less an inner one without a width (flutter:
        // painting/box_border.dart:686-701, 337-351).
        width: line.hairline ? 1 / Screen.devicePixelRatio : root.thickness
        height: Math.max(0, root.height - root.indent - root.endIndent)
        radius: line.hairline ? 0 : root.radius
        color: root.color
        // The source's paints are antialiased (flutter 3.47.9:
        // engine/src/flutter/lib/ui/painting.dart:1381-1387): a line between two columns
        // of pixels is half in each. The hairline is one column of pixels wherever it lies.
        antialiasing: !line.hairline
    }
}
