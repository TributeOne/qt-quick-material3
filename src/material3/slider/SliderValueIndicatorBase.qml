// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the value indicators of its Slider and its
// RangeSlider have in common, DropSliderValueIndicatorShape (slider_parts.dart:794-985) and
// RectangularRangeSliderValueIndicatorShape (slider_value_indicator_shape.dart:299-497).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// A value indicator of a slider: a box with a text for the value and a tip that points to the
// thumb. Not an interface for apps.
//
// It is in the window's overlay while it shows, as the source's is (slider.dart:976-983,
// 1018-1022, range_slider.dart:861-867, 932-950), so no page cuts it off, and takes no pointer.
// While it does not show it is a child of the slider and lays out no text.
//
// The item has no size. Its origin is the tip, above the center of the thumb, and it grows
// from there (slider_parts.dart:853, 948-949, slider_value_indicator_shape.dart:477-478).
Item {
    id: root

    required property Item slider
    required property SliderMotionBase motion
    // The x of the thumb's center in the slider
    required property real center
    property string text
    property bool labelled: root.text !== ""

    // What the two have of their own: how far the tip is above the center of the thumb and how
    // high it is, the box, and the text
    required property real tipDistance
    required property real tipHeight
    required property real boxWidth
    required property real boxHeight
    required property real boxRadius
    // The box ends that far above the tip's point
    required property real boxDistance
    required property textStyle textStyle
    required property color color

    readonly property bool shown: root.motion.indicatorShown && root.labelled

    // The parts, for tests
    readonly property Item boxItem: box
    readonly property Item labelItem: label

    property real shift: 0

    // Finds the place again: the thumb moves, and so may a page below
    function follow() {
        if (!root.shown || !root.parent)
            return;
        const center = root.slider.mapToItem(null, root.center, root.slider.height / 2);
        const tip = root.parent.mapFromItem(null, center.x, center.y);
        root.x = tip.x;
        root.y = tip.y - root.tipDistance;
        root.shift = root.motion.indicatorShift(root.boxWidth, center.x, root.slider.Window.width, root.textStyle.textScale);
    }

    parent: root.shown ? root.slider.T.Overlay.overlay : root.slider
    visible: root.shown
    enabled: false
    scale: root.motion.indicatorScale
    transformOrigin: Item.TopLeft
    // above what else is in the overlay, such as the dialog the slider is in
    z: 1
    // the slider tells its value itself
    Accessible.ignored: true

    onShownChanged: root.follow()
    onBoxWidthChanged: root.follow()
    onCenterChanged: root.follow()
    Component.onCompleted: root.follow()

    // Before each picture that is drawn while the indicator shows: a list that scrolls below
    // moves the slider without a change of the slider's own
    Connections {
        target: root.shown ? root.slider.Window.window : null

        function onAfterAnimating() {
            root.follow();
        }
    }

    // The tip: a triangle twice as wide as high (slider_parts.dart:955-958,
    // slider_value_indicator_shape.dart:466-469), the lower half of a square that stands on
    // its corner
    Item {
        x: -root.tipHeight
        y: -root.tipHeight
        width: 2 * root.tipHeight
        height: root.tipHeight
        clip: true

        Rectangle {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -root.tipHeight / 2
            anchors.alignWhenCentered: false
            width: root.tipHeight * Math.SQRT2
            height: width
            rotation: 45
            antialiasing: true
            color: root.color
        }
    }

    Rectangle {
        id: box

        x: root.shift - width / 2
        y: -root.boxDistance - height
        width: root.boxWidth
        height: root.boxHeight
        radius: root.boxRadius
        color: root.color
    }

    // In the middle of the box (slider_parts.dart:971-977,
    // slider_value_indicator_shape.dart:488-494), at most as wide as the window less 64
    // (slider.dart:1181-1189, 1487-1512, range_slider.dart:1094, 1413-1427)
    Label {
        id: label

        x: root.shift - width / 2
        y: box.y + (box.height - height) / 2
        width: Math.min(implicitWidth, Math.max(0, root.slider.Window.width - 64))
        text: root.shown ? root.text : ""
        textFormat: Text.PlainText
        elide: Text.ElideRight
        maximumLineCount: 1
        font: root.textStyle.font
        lineHeight: root.textStyle.pixelLineHeight
        color: root.slider.Theme.colorScheme.onPrimary
    }
}
