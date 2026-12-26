// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Slider paints below the
// thumb: RoundedRectSliderTrackShape and RoundSliderTickMarkShape (slider_parts.dart:427-647)
// and RoundSliderOverlayShape (slider_value_indicator_shape.dart:190-238).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The track of a slider, its background: the inactive and the active part, the secondary
// part, the overlay around the thumb and the tick marks, in the order the source paints them
// (slider.dart:1785-1844). Not an interface for apps.
//
// Nothing here is in a layout and the implicit size never changes: a new value moves and
// resizes rectangles, and that is all.
Item {
    id: root

    required property SliderMotion motion
    property bool mirrored: false
    property real division: 0
    // The place of the secondary value on its way, below 0 for none
    property real secondaryPosition: -1

    // The parts, for tests. The overlay is null until it is first shown.
    readonly property Item activeItem: active
    readonly property Item inactiveItem: inactive
    readonly property Item secondaryItem: secondary
    readonly property alias ticks: ticks
    property Item overlayItem: null

    // BaseSliderTrackShape.getPreferredRect (slider_parts.dart:224-259): the radius of the
    // overlay from each end, trackHeight 4 (slider.dart:2189) in the middle
    readonly property real trackLeft: 24
    readonly property real trackRight: Math.max(root.trackLeft, root.width - 24)
    readonly property real trackHeight: 4
    readonly property real middle: root.height / 2
    readonly property real thumbCenter: root.motion.thumbCenter
    // Where the left and the right part of the track meet, each half a track height beyond
    // the center of the thumb (slider_parts.dart:480-492)
    readonly property real leftEnd: root.thumbCenter + root.trackHeight / 2
    readonly property real rightStart: root.thumbCenter - root.trackHeight / 2
    readonly property bool leftDrawn: root.thumbCenter > root.trackLeft + root.trackHeight / 2
    readonly property bool rightDrawn: root.thumbCenter < root.trackRight - root.trackHeight / 2
    readonly property real secondaryX: root.trackLeft + (root.mirrored ? 1 - root.secondaryPosition : root.secondaryPosition) * (root.trackRight - root.trackLeft)

    // _minPreferredTrackWidth and the overlay (slider.dart:1182, 1707-1721)
    implicitWidth: 144 + 48
    implicitHeight: 48

    Connections {
        target: root.motion

        function onOverlayChanged() {
            if (root.motion.overlayShown && root.overlayItem === null)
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
        color: root.motion.secondaryTrackColor
        visible: root.secondaryPosition >= 0 && (root.mirrored ? root.secondaryX < root.thumbCenter : root.secondaryX > root.thumbCenter)
    }

    // most sliders of a page never show one
    Component {
        id: overlayComponent

        Rectangle {
            x: root.thumbCenter - width / 2
            y: root.middle - height / 2
            width: 2 * root.motion.overlayRadius
            height: width
            radius: width / 2
            color: root.motion.overlayColor
            visible: root.motion.overlayShown
        }
    }

    // Circles with a quarter of the track's height as their radius (slider_parts.dart:598-604),
    // on the way of the thumb (slider.dart:1817-1843)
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
            // above the overlay, which is made later
            z: 1
            width: root.trackHeight / 2
            height: width
            radius: width / 2
            color: root.motion.tickIsActive(tick.position, root.motion.shownPosition) ? root.motion.activeTickColor : root.motion.inactiveTickColor
        }
    }
}
