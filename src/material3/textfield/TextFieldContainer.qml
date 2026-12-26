// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the _InputBorderPainter of its InputDecorator
// paints (input_decorator.dart) with the borders of input_border.dart.
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The container of the style's TextField and MultilineTextField, and nothing an app uses: the
// fill, inside the border's outer shape, which has all four corners rounded by 4 for an outline
// (input_border.dart:333, :430-432) and the two upper ones for an underline
// (input_border.dart:155-158, :206-208)
Rectangle {
    id: root

    // What computes the colors and the border
    required property TextFieldDecoration look
    // The underline as it is drawn
    readonly property alias underlineItem: underline

    topLeftRadius: 4
    topRightRadius: 4
    bottomLeftRadius: root.look.outlined ? 4 : 0
    bottomRightRadius: root.look.outlined ? 4 : 0
    color: root.look.containerColor

    // The underline: a line with square ends along the lower edge, inside the
    // container (input_border.dart:268-273)
    Rectangle {
        id: underline

        visible: !root.look.outlined
        y: parent.height - underline.height
        width: parent.width
        height: root.look.borderWidth
        color: root.look.borderColor
        // While the spring of its width is on its way (Material 3 Expressive) the line is as
        // wide as the spring says, also between whole pixels and beyond 2, as Compose's
        // indicator is drawn; at rest, and with Material 3, its edges lie on whole pixels
        antialiasing: root.look.sprung && root.look.widthSpring.running
    }

    // The outline, inside the container's edge, open where the floated label is
    // (input_border.dart:540-569): radius is the outer one, as the source's border
    // has it before the stroke is taken off (input_border.dart:552-553)
    Outline {
        anchors.fill: parent
        visible: root.look.outlined
        color: root.look.borderColor
        strokeWidth: root.look.borderWidth
        radius: 4
        gapStart: root.look.gapStart
        gapExtent: root.look.gapExtent
    }
}
