// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the two value indicators of its RangeSlider and which
// of them has a ring (range_slider.dart:1897-2024).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The value indicators of a range slider, that of the thumb that was changed last above the
// other. Not an interface for apps.
Item {
    id: root

    required property Item slider
    required property RangeSliderMotion motion
    property bool mirrored: false
    property string startText
    property string endText

    // For tests
    readonly property SliderValueIndicatorBase firstItem: first
    readonly property SliderValueIndicatorBase secondItem: second

    // The source has the two labels or none (RangeLabels, range_slider.dart:303)
    readonly property bool labelled: root.startText !== "" || root.endText !== ""
    // range_slider.dart:1897, 1970-2005: half of each, without the scale of the moment, and
    // what they are moved towards each other
    readonly property real innerOverflow: (first.fullWidth + second.fullWidth) / 2 + (root.mirrored ? second.shift - first.shift : first.shift - second.shift)
    readonly property bool overlapping: Math.abs(root.motion.secondCenter - root.motion.firstCenter) < root.innerOverflow

    Accessible.ignored: true

    RangeSliderValueIndicator {
        id: first

        slider: root.slider
        motion: root.motion
        center: root.motion.firstCenter
        text: root.startText
        labelled: root.labelled
        color: root.motion.indicatorColor
        ringed: root.motion.firstOnTop && root.overlapping
        z: root.motion.firstOnTop ? 2 : 1
    }

    RangeSliderValueIndicator {
        id: second

        slider: root.slider
        motion: root.motion
        center: root.motion.secondCenter
        text: root.endText
        labelled: root.labelled
        color: root.motion.indicatorColor
        ringed: !root.motion.firstOnTop && root.overlapping
        z: root.motion.firstOnTop ? 1 : 2
    }
}
