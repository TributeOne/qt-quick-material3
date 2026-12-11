// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): what its Switch paints (switch.dart, the painter
// _SwitchPainter) with the defaults of Material 3 (generated/switch_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The picture of a switch: the track and the thumb, in the box the source's Switch has.
// The indicator of Switch and of SwitchListTile, not an interface for apps.
//
// The box is the track (52 by 32) with the source's padding of 4 at each side
// (generated/switch_defaults_m3.g.dart:140) and its smallest height: 60 by 40, or 60 by 48
// when padded, which is the tap target size MaterialTapTargetSize.padded
// (switch.dart:582-591, generated/switch_defaults_m3.g.dart:195-201, 228).
//
// Built in this stage: off and on, enabled and settled. Open, and so not drawn as the
// source draws it: the hovered, focused and pressed states (the radial reaction around
// the thumb, the pressed thumb of 28, the other thumb and track colors), the disabled
// state, the thumb's way from one side to the other, icons and images in the thumb. The
// colors are roles of the color scheme, so the dark theme follows, but it has not been
// compared with the original.
Item {
    id: root

    property bool checked: false
    // The thumb of a checked switch is at the left: a layout from right to left
    // (switch.dart:1491-1494)
    property bool mirrored: false
    // MaterialTapTargetSize.padded: eight pixels higher
    property bool padded: false

    // The parts, for tests
    readonly property Item trackItem: track
    readonly property Item thumbItem: thumb

    // generated/switch_defaults_m3.g.dart:213, 210
    readonly property real trackWidth: 52
    readonly property real trackHeight: 32
    // The diameter of the thumb: 24 when on, 16 when off
    // (generated/switch_defaults_m3.g.dart:152, 189)
    readonly property real thumbSize: root.checked ? 24 : 16
    // Where the thumb is on its way of trackWidth - trackHeight, as the source's
    // visualPosition (switch.dart:1491-1494, 807-838)
    readonly property real visualPosition: root.checked !== root.mirrored ? 1 : 0

    // switchWidth 52 plus the padding 4 and 4; switchMinSize.height 40, plus 8 when padded
    // (generated/switch_defaults_m3.g.dart:140, 195-201, 228; constants.dart:27)
    implicitWidth: 52 + 4 + 4
    implicitHeight: root.padded ? 48 : 40

    Rectangle {
        id: track

        // _computeTrackPaintOffset (switch.dart:1687-1692): in the middle of the box
        x: (root.width - track.width) / 2
        y: (root.height - track.height) / 2
        width: root.trackWidth
        height: root.trackHeight
        radius: root.trackHeight / 2 // switch.dart:1725
        // generated/switch_defaults_m3.g.dart:69, 80
        color: root.checked ? root.Theme.colorScheme.primary : root.Theme.colorScheme.surfaceContainerHighest
        // The outline is a stroke of 2 along the rectangle one pixel inside the track
        // (switch.dart:1731-1748, generated/switch_defaults_m3.g.dart:134): the outer two
        // pixels of the track, which is the border of a Rectangle. A selected switch has
        // a transparent one (generated/switch_defaults_m3.g.dart:88), which is none.
        border.width: root.checked ? 0 : 2
        border.color: root.Theme.colorScheme.outline // generated/switch_defaults_m3.g.dart:93
    }

    Rectangle {
        id: thumb

        // _computeThumbPaintOffset (switch.dart:1696-1710): the center of the thumb is on
        // the middle line of the track, half a track height from its left end plus the
        // way gone
        x: track.x + root.trackHeight / 2 - thumb.width / 2 + root.visualPosition * (root.trackWidth - root.trackHeight)
        y: track.y + (root.trackHeight - thumb.height) / 2
        width: root.thumbSize
        height: root.thumbSize
        radius: root.thumbSize / 2 // StadiumBorder (switch.dart:1465)
        // generated/switch_defaults_m3.g.dart:35, 46. No shadow: kElevationToShadow[0]
        // (generated/switch_defaults_m3.g.dart:207).
        color: root.checked ? root.Theme.colorScheme.onPrimary : root.Theme.colorScheme.outline
    }
}
