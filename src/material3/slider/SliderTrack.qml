// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Slider paints below the
// thumb: RoundedRectSliderTrackShape (slider_parts.dart:427-567) and RoundSliderOverlayShape
// (slider_value_indicator_shape.dart:190-238).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The track of a slider, its background: the inactive and the active part, the secondary
// part, the overlay around the thumb and the tick marks, in the order the source paints them
// (slider.dart:1785-1844). Not an interface for apps.
SliderTrackBase {
    id: root

    readonly property SliderMotion core: root.motion as SliderMotion
    // The place of the secondary value on its way, below 0 for none
    property real secondaryPosition: -1

    // The parts, for tests. The overlay is null until it is first shown.
    readonly property Item activeItem: active
    readonly property Item inactiveItem: inactive
    readonly property Item secondaryItem: secondary
    property Item overlayItem: null

    readonly property real thumbCenter: root.core.thumbCenter
    // Where the left and the right part of the track meet, each half a track height beyond
    // the center of the thumb (slider_parts.dart:480-492)
    readonly property real leftEnd: root.thumbCenter + root.trackHeight / 2
    readonly property real rightStart: root.thumbCenter - root.trackHeight / 2
    readonly property bool leftDrawn: root.thumbCenter > root.trackLeft + root.trackHeight / 2
    readonly property bool rightDrawn: root.thumbCenter < root.trackRight - root.trackHeight / 2
    readonly property real secondaryX: root.trackLeft + (root.mirrored ? 1 - root.secondaryPosition : root.secondaryPosition) * (root.trackRight - root.trackLeft)

    activeUpTo: root.core.shownPosition

    Connections {
        target: root.core

        function onOverlayChanged() {
            if (root.core.overlayShown && root.overlayItem === null)
                root.overlayItem = overlayComponent.createObject(root) as Item;
        }
    }

    Rectangle {
        id: inactive

        x: root.mirrored ? root.trackLeft : root.rightStart
        y: root.middle - height / 2
        width: root.mirrored ? root.leftEnd - root.trackLeft : root.trackRight - root.rightStart
        height: root.trackHeight
        radius: height / 2
        color: root.motion.inactiveTrackColor
        visible: root.mirrored ? root.leftDrawn : root.rightDrawn
    }

    // additionalActiveTrackHeight 2 (slider_parts.dart:443, 510-523)
    Rectangle {
        id: active

        x: root.mirrored ? root.rightStart : root.trackLeft
        y: root.middle - height / 2
        width: root.mirrored ? root.trackRight - root.rightStart : root.leftEnd - root.trackLeft
        height: root.trackHeight + 2
        radius: height / 2
        color: root.motion.activeTrackColor
        visible: root.mirrored ? root.rightDrawn : root.leftDrawn
    }

    // From the center of the thumb, where it is square, to the secondary value, only beyond
    // the thumb (slider_parts.dart:525-565)
    Rectangle {
        id: secondary

        x: Math.min(root.thumbCenter, root.secondaryX)
        y: root.middle - height / 2
        width: Math.abs(root.secondaryX - root.thumbCenter)
        height: root.trackHeight
        topLeftRadius: root.mirrored ? height / 2 : 0
        bottomLeftRadius: root.mirrored ? height / 2 : 0
        topRightRadius: root.mirrored ? 0 : height / 2
        bottomRightRadius: root.mirrored ? 0 : height / 2
        color: root.core.secondaryTrackColor
        visible: root.secondaryPosition >= 0 && (root.mirrored ? root.secondaryX < root.thumbCenter : root.secondaryX > root.thumbCenter)
    }

    // most sliders of a page never show one
    Component {
        id: overlayComponent

        SliderOverlay {
            motion: root.motion
            center: root.thumbCenter
            visible: root.core.overlayShown
        }
    }
}
