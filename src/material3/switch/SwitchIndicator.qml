// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what its Switch paints (switch.dart, the painter
// _SwitchPainter) with the defaults of Material 3 (generated/switch_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import Material3

// The picture of a switch: the track, the radial reaction and the thumb, in the box the
// source's Switch has. The indicator of Switch and of SwitchListTile, not an interface for
// apps.
//
// The box is the track (52 by 32) with the source's padding of 4 at each side
// (generated/switch_defaults_m3.g.dart:140) and its smallest height: 60 by 40, or 60 by 48
// when padded, which is the tap target size MaterialTapTargetSize.padded
// (switch.dart:582-591, generated/switch_defaults_m3.g.dart:195-201, 228).
//
// SwitchMotion says what is drawn at a moment: the thumb on its way, its size and the colors
// while the value changes, the thumb and the reaction of a press, the reaction of a hover and
// of the focus, and the drag. It watches the presses of button for that (switchinput.h). A
// disabled switch is the item's effective enabled (that of Switch or SwitchListTile it
// belongs to); its colors change at once (switch.dart:935-989), and it shows no reaction.
//
// Open: icons and images in the thumb. The dark theme and the disabled states have not been
// compared with images of the original; their colors are checked against the source's
// numbers.
Item {
    id: root

    // The button whose presses are those of the switch, a Switch or SwitchDelegate of Qt's
    // templates, and its pressed
    property Item button: null
    property bool pressed: false
    // The states of the reaction: a mouse over the box, the focus from the keyboard
    property bool hovered: false
    property bool focused: false

    property bool checked: false
    // The thumb of a checked switch is at the left: a layout from right to left
    // (switch.dart:1491-1494)
    property bool mirrored: false
    // MaterialTapTargetSize.padded: eight pixels higher
    property bool padded: false

    // The parts, for tests. The reaction is null until it is first shown.
    readonly property Item trackItem: track
    readonly property Item outlineItem: outline
    readonly property Item thumbItem: thumb
    property Item reactionItem: null
    readonly property alias motion: motion

    // generated/switch_defaults_m3.g.dart:213, 210
    readonly property real trackWidth: 52
    readonly property real trackHeight: 32
    // Where the thumb is on its way of trackWidth - trackHeight, as the source's
    // visualPosition (switch.dart:1491-1494, 807-838); beyond the ends for a moment
    readonly property real visualPosition: root.mirrored ? 1 - motion.position : motion.position

    // What motion tells of a press in the button changed (its pressOnSwitch, tapDown and
    // tapLost)
    signal pressChanged

    // Shows the state of the moment without a way to it: for a switch that gets another row
    function settle() {
        motion.settle();
    }

    // switchWidth 52 plus the padding 4 and 4; switchMinSize.height 40, plus 8 when padded
    // (generated/switch_defaults_m3.g.dart:140, 195-201, 228; constants.dart:27)
    implicitWidth: 52 + 4 + 4
    implicitHeight: root.padded ? 48 : 40

    SwitchMotion {
        id: motion

        control: root.button
        area: root
        enabled: root.enabled
        checked: root.checked
        mirrored: root.mirrored
        pressed: root.pressed
        hovered: root.hovered
        focused: root.focused
        colorScheme: root.Theme.colorScheme
        onPressChanged: root.pressChanged()
        onReactionShownChanged: {
            if (motion.reactionShown && root.reactionItem === null)
                root.reactionItem = reactionComponent.createObject(root) as Item;
        }
    }

    // The clock of the switch, as that of a StateLayer: an animation of the scene that runs
    // only while something moves and counts milliseconds
    NumberAnimation {
        target: motion
        property: "clock"
        from: 0
        to: 3600000
        duration: 3600000
        loops: Animation.Infinite
        running: motion.animating
    }

    Rectangle {
        id: track

        // _computeTrackPaintOffset (switch.dart:1687-1692): in the middle of the box
        x: (root.width - track.width) / 2
        y: (root.height - track.height) / 2
        width: root.trackWidth
        height: root.trackHeight
        radius: root.trackHeight / 2 // switch.dart:1725
        color: motion.trackColor

        // The outline is a stroke of 2 along the rectangle one pixel inside the track,
        // painted over the track (switch.dart:1731-1748,
        // generated/switch_defaults_m3.g.dart:134): the outer two pixels of the track, which
        // is the border of a Rectangle over it. Not the track's own border, which a
        // Rectangle does not draw over its fill: a disabled switch has an outline that is
        // not opaque over a track that is not opaque either. A switch that is on has a
        // transparent one (:87-88), which is drawn as none.
        Rectangle {
            id: outline

            anchors.fill: parent
            radius: track.radius
            color: "#00000000"
            border.width: 2
            border.color: motion.outlineColor
            visible: motion.outlineColor.a > 0
        }
    }

    // The reaction, between the track and the thumb (switch.dart:1681-1683): most switches of
    // a list never show one. Its center is half the thumb's height from the thumb's left end,
    // on the middle line (switch.dart:1676-1679).
    Component {
        id: reactionComponent

        Rectangle {
            x: thumb.x + thumb.height / 2 - motion.reactionRadius
            y: root.height / 2 - motion.reactionRadius
            width: 2 * motion.reactionRadius
            height: 2 * motion.reactionRadius
            radius: motion.reactionRadius
            color: motion.reactionColor
            visible: motion.reactionShown
        }
    }

    Rectangle {
        id: thumb

        // above the reaction, which is made after it
        z: 1
        // _computeThumbPaintOffset (switch.dart:1696-1710): the center of the thumb is on
        // the middle line of the track, half a track height from its left end plus the
        // way gone
        x: track.x + root.trackHeight / 2 - thumb.width / 2 + root.visualPosition * (root.trackWidth - root.trackHeight)
        y: track.y + (root.trackHeight - thumb.height) / 2
        width: motion.thumbWidth
        height: motion.thumbHeight
        radius: thumb.height / 2 // StadiumBorder (switch.dart:1465)
        // No shadow: kElevationToShadow[0] (generated/switch_defaults_m3.g.dart:207)
        color: motion.thumbColor
    }
}
