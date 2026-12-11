// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the widget Divider (divider.dart) with its
// Material 3 defaults (generated/divider_defaults_m3.g.dart), and how the Flutter framework
// 3.47.9 (https://github.com/flutter/flutter) paints the border the widget is made of
// (painting/box_border.dart, painting/borders.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A thin horizontal line with room above and below it. The item is as high as the room
// the divider takes, 16 unless it is given a height (the source's argument height), and
// the line lies in the middle of it. It has no width of its own beyond its indents: give
// it one, with anchors or a layout.
//
//     Divider {
//         anchors.left: parent.left
//         anchors.right: parent.right
//         indent: 16
//     }
//
// A thickness of 0 is a hairline: one pixel of the screen, whatever its pixel ratio.
//
// For assistive technology the divider is a separator. It takes no input and no focus.
Item {
    id: root

    // The height of the line. 1.0 in Material 3 (generated/divider_defaults_m3.g.dart:12).
    // With 0 the line is one pixel of the screen (divider.dart:100-101; flutter:
    // painting/borders.dart:113-114).
    property real thickness: 1

    // The room before the line and after it, at the start and the end of the layout
    // direction (divider.dart:224): with LayoutMirroring the start is on the right. Both 0
    // (generated/divider_defaults_m3.g.dart:12).
    property real indent: 0
    property real endIndent: 0

    // generated/divider_defaults_m3.g.dart:17
    property color color: root.Theme.colorScheme.outlineVariant

    // The radius of the line's corners; the source's radius with the same value for every
    // corner (divider.dart:130, 226). None by default: the defaults name none
    // (generated/divider_defaults_m3.g.dart:12). A radius that is too long for the line is
    // shortened to half of its thickness, as the source's rounded rectangle does it
    // (flutter 3.47.9: engine/src/flutter/lib/ui/geometry.dart:1378-1383). A hairline has
    // no radius (flutter: painting/box_border.dart:683-688, 741).
    property real radius: 0

    // For measuring and tests: the painted line, exactly its box.
    readonly property Item lineItem: line

    // The start and the end indent: the least the box needs (divider.dart:224)
    implicitWidth: root.indent + root.endIndent
    // The source's height, DividerThemeData.space (divider.dart:214, 220;
    // generated/divider_defaults_m3.g.dart:12)
    implicitHeight: 16

    // The source gives its divider no semantics. Qt has a role for "an object that divides
    // space into two regions" (doc.qt.io/qt-6/qaccessible.html#Role-enum), which the
    // separators of Qt Quick Controls carry. Not focusable, as every item is unless it
    // says so.
    Accessible.role: Accessible.Separator

    Rectangle {
        id: line

        // BorderSide(width: 0.0) is a hairline, painted as a line of the width 0
        // (divider.dart:228; flutter: painting/borders.dart:938-947), which the engine
        // draws one pixel of the screen thick.
        readonly property bool hairline: root.thickness <= 0

        // margin: EdgeInsetsDirectional.only(start: indent, end: endIndent)
        // (divider.dart:224)
        x: root.LayoutMirroring.enabled ? root.endIndent : root.indent
        // Center (divider.dart:221), between pixels too: a line of 1 in a room of 16
        // begins at 7.5.
        y: (root.height - line.height) / 2
        width: Math.max(0, root.width - root.indent - root.endIndent)
        // Container(height: thickness) (divider.dart:223). Its one border, at the bottom
        // and as wide as the box is high (divider.dart:227-229), fills the box: without a
        // radius as a filled path (flutter: painting/borders.dart:934-947), with one as the
        // rounded box less an inner one without a height (flutter:
        // painting/box_border.dart:686-701, 337-351).
        height: line.hairline ? 1 / Screen.devicePixelRatio : root.thickness
        radius: line.hairline ? 0 : root.radius
        color: root.color
        // The source's paints are antialiased (flutter 3.47.9:
        // engine/src/flutter/lib/ui/painting.dart:1381-1387): a line between two rows of
        // pixels is half in each. The hairline is one row of pixels wherever it lies.
        antialiasing: !line.hairline
    }
}
