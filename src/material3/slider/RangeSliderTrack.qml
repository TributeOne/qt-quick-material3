// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its RangeSlider paints below the thumbs:
// RoundedRectRangeSliderTrackShape and RoundRangeSliderTickMarkShape
// (range_slider_parts.dart:595-772) and RoundSliderOverlayShape
// (slider_value_indicator_shape.dart:190-238).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The track of a range slider, its background: an inactive part at each end, the active part
// between the thumbs, the circles around the thumbs and the tick marks, in the order the
// source paints them (range_slider.dart:1778-1895). Not an interface for apps.
SliderTrackBase {
    id: root

    readonly property RangeSliderMotion core: root.motion as RangeSliderMotion

    // The parts, for tests. An overlay is null until it is first shown.
    readonly property Item leftItem: left
    readonly property Item rightItem: right
    readonly property Item activeItem: active
    property Item firstOverlayItem: null
    property Item secondOverlayItem: null
    property Item focusItem: null

    // startThumbCenter and endThumbCenter in the order of the screen
    // (range_slider_parts.dart:640-643)
    readonly property real leftCenter: root.mirrored ? root.core.secondCenter : root.core.firstCenter
    readonly property real rightCenter: root.mirrored ? root.core.firstCenter : root.core.secondCenter

    // Only the tick marks between the thumbs, not those below them
    // (range_slider_parts.dart:753-762)
    activeAfter: root.core.firstShown + 1e-6
    activeUpTo: root.core.secondShown - 1e-6

    Connections {
        target: root.core

        function onOverlayChanged() {
            if (root.core.firstOverlayShown && root.firstOverlayItem === null)
                root.firstOverlayItem = firstOverlay.createObject(root) as Item;
            if (root.core.secondOverlayShown && root.secondOverlayItem === null)
                root.secondOverlayItem = secondOverlay.createObject(root) as Item;
            if (root.core.focusShown !== RangeSliderMotion.NoThumb && root.focusItem === null)
                root.focusItem = focusOverlay.createObject(root) as Item;
        }
    }

    // range_slider_parts.dart:656-679
    Rectangle {
        id: left

        x: root.trackLeft
        y: root.middle - height / 2
        width: Math.max(0, root.leftCenter - root.trackLeft)
        height: root.trackHeight
        topLeftRadius: height / 2
        bottomLeftRadius: height / 2
        color: root.motion.inactiveTrackColor
    }

    Rectangle {
        id: right

        x: root.rightCenter
        y: root.middle - height / 2
        width: Math.max(0, root.trackRight - root.rightCenter)
        height: root.trackHeight
        topRightRadius: height / 2
        bottomRightRadius: height / 2
        color: root.motion.inactiveTrackColor
    }

    // additionalActiveTrackHeight 2, and half a track height beyond the centers of the thumbs,
    // with the radius of the inactive parts (range_slider_parts.dart:680-689)
    Rectangle {
        id: active

        x: root.leftCenter - root.trackHeight / 2
        y: root.middle - height / 2
        width: root.rightCenter - root.leftCenter + root.trackHeight
        height: root.trackHeight + 2
        radius: root.trackHeight / 2
        color: root.motion.activeTrackColor
    }

    // most sliders of a page never show one
    Component {
        id: firstOverlay

        SliderOverlay {
            motion: root.motion
            center: root.core.firstCenter
            visible: root.core.firstOverlayShown
        }
    }

    Component {
        id: secondOverlay

        SliderOverlay {
            motion: root.motion
            center: root.core.secondCenter
            visible: root.core.secondOverlayShown
        }
    }

    // That of the focus has its whole size at once, below the other of the same thumb
    // (range_slider.dart:1798-1831)
    Component {
        id: focusOverlay

        SliderOverlay {
            motion: root.motion
            center: root.core.focusShown === RangeSliderMotion.FirstThumb ? root.core.firstCenter : root.core.secondCenter
            width: 48
            visible: root.core.focusShown !== RangeSliderMotion.NoThumb
        }
    }
}
