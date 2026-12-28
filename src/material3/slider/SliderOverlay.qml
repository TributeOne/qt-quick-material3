// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the circle around the thumb of its Slider and its
// RangeSlider, RoundSliderOverlayShape (slider_value_indicator_shape.dart:190-238).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The circle around a thumb, in the track. Not an interface for apps.
Rectangle {
    id: root

    required property SliderMotionBase motion
    // The x of the thumb's center
    required property real center

    x: root.center - width / 2
    y: ((root.parent?.height ?? 0) - height) / 2
    width: 2 * root.motion.overlayRadius
    height: width
    radius: width / 2
    color: root.motion.overlayColor
}
