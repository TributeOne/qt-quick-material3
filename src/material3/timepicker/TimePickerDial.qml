// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the dial of its time
// picker shows (time_picker.dart, _DialPainter).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Material3

// What is seen of the dial of a TimePicker (timedial.h): the circle, the numbers, the selector with
// its hand and, over it, the numbers once more in another color, as much of them as the selector
// covers (T:1039-1116). Not for apps. Short references: T time_picker.dart, G
// generated/time_picker_defaults_m3.g.dart.
//
// The numbers of the other color are drawn into a layer of their own, and the selector's circle is
// filled with its part of that. Qt Quick's software renderer has no such fill; there the number that
// the selector covers most has the other color as a whole, and all others none of it.
//
// It has nothing for assistive technology and takes no focus, as in the source (T:1692, 3077): the
// hour and the minute above it have the value.
TimeDial {
    id: root

    readonly property textStyle numberStyle: root.Theme.textTheme.bodyLarge.clampTextScale(2) // T:1510, G:149
    readonly property colorScheme colors: root.Theme.colorScheme
    readonly property bool cuts: root.GraphicsInfo.api !== GraphicsInfo.Software

    // The parts, for measuring and tests
    readonly property Rectangle circleItem: circle
    readonly property Rectangle selectorItem: selectorCircle
    readonly property Rectangle handItem: hand
    readonly property Rectangle dotItem: dot
    // What covers the selector's part of the numbers
    readonly property Item coverItem: cover

    function numberItem(index: int): Label {
        return numbers.itemAt(index) as Label;
    }

    function chosenNumberItem(index: int): Label {
        return chosenNumbers.itemAt(index) as Label;
    }

    Accessible.ignored: true
    // flutter: widgets/scroll_configuration.dart:127-136
    averagesFingers: root.Theme.platform === Theme.IOS || root.Theme.platform === Theme.MacOS

    component Number: Label {
        id: number

        required property int index
        required property string modelData
        // Read here, so that the place follows the size of the dial and the number of numbers
        readonly property point place: root.dialRadius > 0 && root.model.numbers.length > 0 ? root.numberPlace(number.index) : Qt.point(0, 0)

        Accessible.ignored: true
        text: number.modelData
        textFormat: Text.PlainText
        font: root.numberStyle.font
        lineHeight: root.numberStyle.pixelLineHeight
    }

    Rectangle {
        id: circle

        x: root.middle.x - root.dialRadius
        y: root.middle.y - root.dialRadius
        width: 2 * root.dialRadius
        height: circle.width
        radius: root.dialRadius
        antialiasing: true
        color: root.colors.surfaceContainerHighest // G:109-111
    }

    Repeater {
        id: numbers

        model: root.model.numbers

        delegate: Number {
            id: plain

            x: plain.place.x - plain.width / 2
            y: plain.place.y - plain.height / 2
            color: root.colors.onSurface // G:139-146
        }
    }

    // centerRadius (G:134-136)
    Rectangle {
        x: root.middle.x - 4
        y: root.middle.y - 4
        width: 8
        height: 8
        radius: 4
        antialiasing: true
        color: root.colors.primary
    }

    // dotRadius (G:129-131)
    Rectangle {
        id: selectorCircle

        x: root.selector.x - 24
        y: root.selector.y - 24
        width: 48
        height: 48
        radius: 24
        antialiasing: true
        color: root.colors.primary // G:114-116
    }

    // handWidth (G:124-126)
    Rectangle {
        id: hand

        x: root.middle.x
        y: root.middle.y - 1
        width: root.selectorDistance
        height: 2
        transformOrigin: Item.Left
        rotation: root.handAngle
        antialiasing: true
        color: root.colors.primary
    }

    // T:1101-1108
    Rectangle {
        id: dot

        x: root.selector.x - 2
        y: root.selector.y - 2
        width: 4
        height: 4
        radius: 2
        antialiasing: true
        visible: root.betweenNumbers
        color: root.colors.onPrimary
    }

    // The numbers of the color on the selector: a picture of them for the circle, or, without that,
    // the one that is covered
    Item {
        id: chosen

        // On whole pixels, and of a size that is whole in them at every ratio in eighths
        x: Math.floor(root.middle.x - root.dialRadius)
        y: Math.floor(root.middle.y - root.dialRadius)
        width: 8 * Math.ceil((2 * root.dialRadius + 1) / 8)
        height: chosen.width
        visible: !root.cuts
        layer.enabled: root.cuts

        Repeater {
            id: chosenNumbers

            model: root.model.numbers

            delegate: Number {
                id: covered

                x: covered.place.x - chosen.x - covered.width / 2
                y: covered.place.y - chosen.y - covered.height / 2
                visible: root.cuts || root.coveredNumber === covered.index
                color: root.colors.onPrimary
            }
        }
    }

    Shape {
        id: cover

        x: selectorCircle.x
        y: selectorCircle.y
        width: 48
        height: 48
        visible: root.cuts
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillColor: "transparent"
            strokeColor: "transparent"
            strokeWidth: -1
            fillItem: root.cuts ? chosen : null
            // the place of the layer, seen from the shape
            fillTransform: Qt.matrix4x4(1, 0, 0, chosen.x - cover.x, 0, 1, 0, chosen.y - cover.y, 0, 0, 1, 0, 0, 0, 0, 1)

            PathRectangle {
                width: 48
                height: 48
                radius: 24
            }
        }
    }
}
