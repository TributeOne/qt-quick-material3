// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the place of the track of its Slider and its
// RangeSlider and their tick marks (slider_parts.dart:224-259, 569-647;
// range_slider_parts.dart:415-458, 716-772).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// What the tracks of a slider and a range slider have in common. Not an interface for apps.
//
// Nothing here is in a layout and the implicit size never changes: a new value moves and
// resizes rectangles, and that is all.
Item {
    id: root

    required property SliderMotionBase motion
    property bool mirrored: false
    property real division: 0
    // The way of the values, on which tick marks have the color of the active track: after the
    // first position, up to and with the second
    property real activeAfter: -1
    property real activeUpTo: 0

    // For tests
    readonly property alias ticks: ticks

    // BaseSliderTrackShape.getPreferredRect (slider_parts.dart:224-259) and that of the range
    // slider (range_slider_parts.dart:415-458): the radius of the overlay from each end,
    // trackHeight 4 (slider.dart:2189, range_slider.dart:2275) in the middle
    readonly property real trackLeft: 24
    readonly property real trackRight: Math.max(root.trackLeft, root.width - 24)
    readonly property real trackHeight: 4
    readonly property real middle: root.height / 2

    // _minPreferredTrackWidth and the overlay (slider.dart:1182, 1707-1721,
    // range_slider.dart:1087, 1682-1698)
    implicitWidth: 144 + 48
    implicitHeight: 48

    // Circles with a quarter of the track's height as their radius (slider_parts.dart:598-604,
    // range_slider_parts.dart:726-729), on the way of the thumb (slider.dart:1817-1843,
    // range_slider.dart:1867-1895)
    Repeater {
        id: ticks

        model: root.motion.tickCount(root.division, root.motion.travelLength)

        Rectangle {
            id: tick

            required property int index
            // not above 1: the step of a whole division is not exact
            readonly property real position: Math.min(1, tick.index * root.division)

            x: root.motion.travelStart + (root.mirrored ? 1 - tick.position : tick.position) * root.motion.travelLength - width / 2
            y: root.middle - height / 2
            // above the track and the overlay
            z: 1
            width: root.trackHeight / 2
            height: width
            radius: width / 2
            color: tick.position > root.activeAfter && root.motion.tickIsActive(tick.position, root.activeUpTo) ? root.motion.activeTickColor : root.motion.inactiveTickColor
        }
    }
}
