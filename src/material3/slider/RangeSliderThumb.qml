// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the thumb of its RangeSlider,
// RoundRangeSliderThumbShape (range_slider_parts.dart:785-883).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A thumb of a range slider, one of its handles: that of a Slider, and a ring in the color of
// the surface where it lies over the other thumb. Not an interface for apps.
SliderThumb {
    id: root

    // The control, which makes a handle its child
    readonly property T.RangeSlider slider: root.parent as T.RangeSlider
    property bool ringed: false

    // For QAccessibleValueInterface, which reads these of the item
    readonly property real from: root.slider?.from ?? 0
    readonly property real to: root.slider?.to ?? 0
    readonly property real stepSize: root.slider?.stepSize ?? 0

    y: ((root.slider?.height ?? 0) - height) / 2

    // range_slider.dart:2055-2155
    Accessible.role: Accessible.Slider
    Accessible.name: root.slider?.Accessible.name ?? ""

    // A stroke of 1 on the edge of the circle, below the shadow
    // (range_slider_parts.dart:846-854)
    Rectangle {
        anchors.centerIn: parent
        z: -1
        width: root.width + 1
        height: width
        radius: width / 2
        color: "transparent"
        border.width: 1
        border.color: root.slider?.Theme.colorScheme.surface ?? "transparent"
        visible: root.ringed
    }
}
