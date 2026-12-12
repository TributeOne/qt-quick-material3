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
// Built: off and on, enabled and disabled, settled, in both themes. A disabled switch is
// the item's effective enabled (that of Switch or SwitchListTile it belongs to). Open, and
// so not drawn as the source draws it: the hovered, focused and pressed states (the radial
// reaction around the thumb, the pressed thumb of 28, the other thumb and track colors),
// the thumb's way from one side to the other, icons and images in the thumb. The dark
// theme has not been compared with images of the original; its colors are the same roles
// of the color scheme.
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
    readonly property Item outlineItem: outline
    readonly property Item thumbItem: thumb

    // The colors by state (generated/switch_defaults_m3.g.dart). A selected switch has a
    // transparent outline (:87-88), which is drawn as none.
    readonly property color trackColor: {
        const colors = root.Theme.colorScheme;
        if (!root.enabled) {
            if (root.checked)
                return root.withOpacity(colors.onSurface, 0.12); // :54-55
            return root.withOpacity(colors.surfaceContainerHighest, 0.12); // :57
        }
        if (root.checked)
            return colors.primary; // :69
        return colors.surfaceContainerHighest; // :80
    }
    readonly property color outlineColor: {
        if (!root.enabled)
            return root.withOpacity(root.Theme.colorScheme.onSurface, 0.12); // :90-91
        return root.Theme.colorScheme.outline; // :93
    }
    // The color the thumb has in its state
    readonly property color thumbStateColor: {
        const colors = root.Theme.colorScheme;
        if (!root.enabled) {
            if (root.checked)
                return colors.surface; // :20-21
            return root.withOpacity(colors.onSurface, 0.38); // :23
        }
        if (root.checked)
            return colors.onPrimary; // :35
        return colors.outline; // :46
    }
    // What the thumb is painted with: its color blended over the color scheme's surface, so
    // that the track does not show through a thumb that is not opaque
    // (switch.dart:1645-1648, 1099)
    readonly property color thumbColor: root.alphaBlend(root.thumbStateColor, root.Theme.colorScheme.surface)

    // generated/switch_defaults_m3.g.dart:213, 210
    readonly property real trackWidth: 52
    readonly property real trackHeight: 32
    // The diameter of the thumb: 24 when on, 16 when off
    // (generated/switch_defaults_m3.g.dart:152, 189)
    readonly property real thumbSize: root.checked ? 24 : 16
    // Where the thumb is on its way of trackWidth - trackHeight, as the source's
    // visualPosition (switch.dart:1491-1494, 807-838)
    readonly property real visualPosition: root.checked !== root.mirrored ? 1 : 0

    // Color.withOpacity keeps 8 bits of the opacity (flutter 3.47.9:
    // engine/src/flutter/lib/ui/painting.dart:345-348)
    function withOpacity(color: color, opacity: real): color {
        return Qt.rgba(color.r, color.g, color.b, Math.round(255 * opacity) / 255);
    }

    // Color.alphaBlend (flutter 3.47.9: engine/src/flutter/lib/ui/painting.dart:468-500):
    // foreground over background, neither of them premultiplied
    function alphaBlend(foreground: color, background: color): color {
        const alpha = foreground.a;
        if (alpha === 0)
            return background;
        const invAlpha = 1 - alpha;
        if (background.a === 1)
            return Qt.rgba(alpha * foreground.r + invAlpha * background.r, alpha * foreground.g + invAlpha * background.g, alpha * foreground.b + invAlpha * background.b, 1);
        const backAlpha = background.a * invAlpha;
        const outAlpha = alpha + backAlpha;
        return Qt.rgba((foreground.r * alpha + background.r * backAlpha) / outAlpha, (foreground.g * alpha + background.g * backAlpha) / outAlpha, (foreground.b * alpha + background.b * backAlpha) / outAlpha, outAlpha);
    }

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
        color: root.trackColor

        // The outline is a stroke of 2 along the rectangle one pixel inside the track,
        // painted over the track (switch.dart:1731-1748,
        // generated/switch_defaults_m3.g.dart:134): the outer two pixels of the track, which
        // is the border of a Rectangle over it. Not the track's own border, which a
        // Rectangle does not draw over its fill: a disabled switch has an outline that is
        // not opaque over a track that is not opaque either.
        Rectangle {
            id: outline

            anchors.fill: parent
            radius: track.radius
            color: "#00000000"
            border.width: 2
            border.color: root.outlineColor
            visible: !root.checked
        }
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
        // No shadow: kElevationToShadow[0] (generated/switch_defaults_m3.g.dart:207)
        color: root.thumbColor
    }
}
