// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): what its InkResponse (ink_well.dart) paints on a
// Material for the states of a control, with its InkHighlight (ink_highlight.dart) and its
// InkRipple (ink_ripple.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// The state layer of a control: the item a control puts over its container to show that
// it is hovered, focused or pressed. It fills the container and is given the container's
// shape, the color of the control's content and the control's states:
//
//     background: Rectangle {
//         radius: Shapes.full
//         color: control.Theme.colorScheme.primary
//
//         StateLayer {
//             anchors.fill: parent
//             radius: parent.radius
//             color: control.Theme.colorScheme.onPrimary
//             hovered: control.hovered
//             focused: control.visualFocus
//             pressed: control.down
//             pressX: control.pressX
//             pressY: control.pressY
//         }
//     }
//
// A button of Qt's is no longer down when its press is released, when a list takes it and
// when the finger leaves it; only the first is a tap. The style's controls call cancel()
// and confirm() for that, see there.
//
// What it draws, as the source does:
// - One highlight per state, in color at the state's opacity. A highlight fades in when
//   its state begins and out when it ends, linearly: over 50 ms for hovered and focused,
//   over 200 ms for pressed (ink_well.dart:1033-1041). The highlights of states that hold
//   together lie over each other (ink_well.dart:889, 1436-1438): a control that is hovered
//   and focused shows both.
// - For every press a ripple in rippleColor at pressedOpacity, under the highlights: a circle
//   that begins at the point of the press with 0.3 of its target radius, grows to the
//   target radius plus 5 and moves to the middle of the item meanwhile, both with the
//   curve Curves.ease (ink_ripple.dart:158, 240-244). The target radius is half of the
//   item's diagonal (ink_ripple.dart:43-53), or of rippleRect's. It fades in over 75 ms. While the press
//   lasts it grows at the pace of one second for the whole way; from the release it takes
//   225 ms for the whole way, stays for 225 ms and fades out over the next 150 ms
//   (ink_ripple.dart:19-26). Ripples of presses that follow each other quickly are drawn
//   together, the newest four of them.
// - All of it clipped to the rounded rectangle of the radii, with antialiased edges.
//
// Nothing is drawn while enabled is false: neither a state nor a ripple that was running.
// While nothing is shown the item draws nothing and runs no animation.
//
// Known deviations from the source: its other splashes are not ported, so the ripple is
// this one on every platform, also where the source's default is InkSparkle (Android,
// theme_data.dart:509-513). A disabled item is empty at once, where the source lets a
// running ripple fade. Shapes other than rounded rectangles are not supported.
Item {
    id: root

    // The color of the layer: the color of the control's content (onSurface, onPrimary,
    // ...). The opacities below are shares of its alpha.
    property color color: "#00000000"

    // The color of the ripple. Bound to color, which is what most components have: their
    // overlay color is one for all states (ink_well.dart:1132-1135). A component whose
    // source gives the splash a color of its own beside the highlight color sets it, as a
    // bare InkWell does with the theme's splashColor (ink_well.dart:1073-1078, 1132-1135;
    // theme_data.dart:595-596). The opacities below are shares of its alpha for the ripple
    // in the same way as of color's alpha for the highlights.
    property color rippleColor: root.color

    // The states of the control. focused is meant as the source shows the focus, for
    // keyboard navigation only: a control's visualFocus, not its activeFocus.
    property bool hovered: false
    property bool focused: false
    property bool pressed: false

    // Where the press that sets pressed happened, in the item's coordinates: the ripple
    // begins there. They are read at the moment pressed becomes true.
    property real pressX: root.width / 2
    property real pressY: root.height / 2

    // The box the ripple grows in, in the item's coordinates: its target radius is half of
    // the box's diagonal and it moves to the box's middle (ink_ripple.dart:43-53, 239-244).
    // Empty, the default, is the item itself. A control whose source clips its ink to less
    // than the InkWell's box sets that box (a segment of a SegmentedButton,
    // segmented_button.dart:1081-1103); what is drawn stays clipped to the item.
    property rect rippleRect: Qt.rect(0, 0, 0, 0)

    // The corner radii, as those of Rectangle: a corner without a radius of its own has
    // radius. Radii that are too long for the item are scaled down together, which makes
    // Shapes.full a stadium.
    property real radius: 0
    property real topLeftRadius: root.radius
    property real topRightRadius: root.radius
    property real bottomLeftRadius: root.radius
    property real bottomRightRadius: root.radius

    // The opacity of the layer in each state. Most components have these values; a control
    // sets what its defaults in the source have otherwise (see StateLayers).
    property real hoverOpacity: StateLayers.hoverOpacity
    property real focusOpacity: StateLayers.focusOpacity
    property real pressedOpacity: StateLayers.pressedOpacity

    // The press was given up without a release, for example because it became a drag:
    // the ripple fades at once, over 75 ms (ink_ripple.dart:23, 208-218). Called in the
    // moment in which pressed becomes false, before it or after it, or instead of it; a
    // control's canceled signal is the place, which Qt emits after it.
    function cancel() {
        ink.cancel();
    }

    // The press ended as a tap, which pressed turning false says as well. For a control whose
    // pressed turns false also when the finger leaves it, where the source's tap is canceled
    // (it moved beyond the touch slop, flutter 3.47.9: gestures/tap.dart:212,
    // recognizer.dart:721-737): cancel() when pressed turns false, and confirm() when the
    // release is told in the same moment. The last of the two counts.
    function confirm() {
        ink.confirm();
    }

    InkFeatures {
        id: ink

        enabled: root.enabled
        hovered: root.hovered
        focused: root.focused
        pressX: root.pressX
        pressY: root.pressY
        pressed: root.pressed
        size: Qt.size(root.width, root.height)
        rippleRect: root.rippleRect
        colorAlpha: root.color.a
        rippleColorAlpha: root.rippleColor.a
        hoverOpacity: root.hoverOpacity
        focusOpacity: root.focusOpacity
        pressedOpacity: root.pressedOpacity
    }

    // The clock of the ink: an animation of the scene, so that it runs with the frames and
    // with whatever drives the scene's animations, and only while something moves. Its
    // length means nothing; it counts milliseconds.
    NumberAnimation {
        target: ink
        property: "clock"
        from: 0
        to: 3600000
        duration: 3600000
        loops: Animation.Infinite
        running: ink.animating
    }

    ShaderEffect {
        readonly property vector4d inkColor: Qt.vector4d(root.color.r, root.color.g, root.color.b, 1)
        readonly property vector4d rippleColor: Qt.vector4d(root.rippleColor.r, root.rippleColor.g, root.rippleColor.b, 1)
        readonly property size itemSize: Qt.size(root.width, root.height)
        readonly property vector4d cornerRadii: ink.cornerRadii(itemSize, root.topLeftRadius, root.topRightRadius, root.bottomLeftRadius, root.bottomRightRadius)
        readonly property real highlightOpacity: ink.highlightOpacity
        readonly property vector4d ripple0: ink.ripple0
        readonly property vector4d ripple1: ink.ripple1
        readonly property vector4d ripple2: ink.ripple2
        readonly property vector4d ripple3: ink.ripple3

        anchors.fill: parent
        visible: ink.drawn
        fragmentShader: "qrc:/qt/qml/Material3/ink/statelayer.frag.qsb"
    }
}
