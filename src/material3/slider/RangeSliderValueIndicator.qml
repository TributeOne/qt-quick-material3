// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): a value indicator of its RangeSlider,
// RectangularRangeSliderValueIndicatorShape (slider_value_indicator_shape.dart:299-497).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// One of the two value indicators of a range slider: a box with a small tip above the thumb,
// and a ring where it lies over the other one. Not an interface for apps.
SliderValueIndicatorBase {
    id: root

    property bool ringed: false

    // _upperRectangleWidth (slider_value_indicator_shape.dart:425-429): the text, at least 16,
    // and 32 more
    readonly property real fullWidth: Math.max(16 * root.textStyle.textScale, root.labelItem.width) + 32

    // _bottomTipYOffset (slider_value_indicator_shape.dart:378)
    tipDistance: 14
    // _triangleHeight (:374)
    tipHeight: 8
    // The scale counts twice, as in the source (:448, 478)
    boxWidth: root.fullWidth * root.motion.indicatorScale
    // _labelPadding, _upperRectRadius (:375, 380, 458-464)
    boxHeight: root.textStyle.pixelLineHeight + 16
    boxRadius: 4
    boxDistance: 8
    // valueIndicatorTextStyle (range_slider.dart:2319-2320) at the text scale of the app
    // (:856-859, 874)
    textStyle: root.slider.Theme.textTheme.bodyLarge

    // The ring: a stroke of 1 along the edge of the box and the tip, below them
    // (slider_value_indicator_shape.dart:479-485)
    Rectangle {
        x: root.boxItem.x - 0.5
        y: root.boxItem.y - 0.5
        z: -1
        width: root.boxItem.width + 1
        height: root.boxItem.height + 1
        radius: root.boxRadius + 0.5
        color: "transparent"
        border.width: 1
        border.color: root.slider.Theme.colorScheme.surface
        visible: root.ringed
    }

    Item {
        x: -width / 2
        y: -root.tipHeight
        z: -1
        width: 2 * root.tipHeight + 2
        height: root.tipHeight + 1
        clip: true
        visible: root.ringed

        Rectangle {
            x: (parent.width - width) / 2
            y: -height / 2
            width: root.tipHeight * Math.SQRT2 + 1
            height: width
            rotation: 45
            antialiasing: true
            color: "transparent"
            border.width: 1
            border.color: root.slider.Theme.colorScheme.surface
        }
    }
}
