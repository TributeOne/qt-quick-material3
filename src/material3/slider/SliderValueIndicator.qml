// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the value indicator of its Slider,
// DropSliderValueIndicatorShape (slider_parts.dart:794-985).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The value indicator of a slider: a drop above the thumb with a text for the value. Not an
// interface for apps.
SliderValueIndicatorBase {
    id: root

    tipDistance: 16
    // slider_parts.dart:955-958
    tipHeight: 10
    // _upperRectangleWidth (slider_parts.dart:899-902): the text, at least 20, and 8 more. The
    // scale counts twice, here and in the scale of the whole, as in the source
    // (slider_parts.dart:929, 949).
    boxWidth: (Math.max(20, root.labelItem.width) + 8) * root.motion.indicatorScale
    // _minRectHeight 28, _rectYOffset 6 (slider_parts.dart:851-852, 938-943), with round ends
    // (:904-911)
    boxHeight: 28
    boxRadius: Math.min(root.boxWidth, root.boxHeight) / 2
    boxDistance: 6
    // valueIndicatorTextStyle (slider.dart:2247-2248) at a text scale of at most 1.3, in the
    // branch of Material 3 (slider.dart:938-945)
    textStyle: root.slider.Theme.textTheme.labelMedium.clampTextScale(1.3)
    color: root.slider.Theme.colorScheme.primary
}
