// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): the value indicator of its Slider,
// DropSliderValueIndicatorShape (slider_parts.dart:794-985).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The value indicator of a slider: a drop above the thumb with a text for the value. Not an
// interface for apps.
//
// It is in the window's overlay while it shows, as the source's is (slider.dart:1048-1055,
// 1090-1094), so no page cuts it off, and takes no pointer. While it does not show it is a
// child of the slider and lays out no text.
//
// The item has no size. Its origin is the tip of the drop, 16 above the center of the thumb,
// and it grows from there (slider_parts.dart:853, 948-949).
Item {
    id: root

    required property Item slider
    required property SliderMotion motion
    property string text

    readonly property bool shown: root.motion.indicatorShown && root.text !== ""

    // The parts, for tests
    readonly property Item boxItem: box
    readonly property Item labelItem: label

    // _upperRectangleWidth (slider_parts.dart:899-902): the text, at least 20, and 8 more. The
    // scale counts twice, here and in the scale of the whole, as in the source
    // (slider_parts.dart:929, 949).
    readonly property real boxWidth: (Math.max(20, label.width) + 8) * root.motion.indicatorScale
    property real shift: 0
    // valueIndicatorTextStyle (slider.dart:2319-2320) at a text scale of at most 1.3, in the
    // branch of Material 3 (slider.dart:1010-1017)
    readonly property textStyle textStyle: root.slider.Theme.textTheme.labelMedium.clampTextScale(1.3)

    // Finds the place again: the thumb moves, and so may a page below
    function follow() {
        if (!root.shown || !root.parent)
            return;
        const center = root.slider.mapToItem(null, root.motion.thumbCenter, root.slider.height / 2);
        const tip = root.parent.mapFromItem(null, center.x, center.y);
        root.x = tip.x;
        root.y = tip.y - 16;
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
    Component.onCompleted: root.follow()

    Connections {
        target: root.motion

        function onPlaceChanged() {
            root.follow();
        }
    }

    // Before each picture that is drawn while the indicator shows: a list that scrolls below
    // moves the slider without a change of the slider's own
    Connections {
        target: root.shown ? root.slider.Window.window : null

        function onAfterAnimating() {
            root.follow();
        }
    }

    // The tip: a triangle 10 high and 20 wide (slider_parts.dart:955-958), the lower half of a
    // square that stands on its corner
    Item {
        x: -10
        y: -10
        width: 20
        height: 10
        clip: true

        Rectangle {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -5
            anchors.alignWhenCentered: false
            width: 10 * Math.SQRT2
            height: width
            rotation: 45
            antialiasing: true
            color: root.slider.Theme.colorScheme.primary
        }
    }

    // _minRectHeight 28, _rectYOffset 6 (slider_parts.dart:851-852, 938-943), with round ends
    // (:904-911)
    Rectangle {
        id: box

        x: root.shift - width / 2
        y: -6 - height
        width: root.boxWidth
        height: 28
        radius: Math.min(width, height) / 2
        color: root.slider.Theme.colorScheme.primary
    }

    // In the middle of the box (slider_parts.dart:971-977), at most as wide as the window less
    // 64 (slider.dart:1253-1261, 1559-1584)
    Label {
        id: label

        x: root.shift - width / 2
        y: -20 - height / 2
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
