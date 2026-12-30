// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): what the dial of its time
// picker shows (time_picker.dart, _DialPainter).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The look of Material 3 Expressive is derived from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the vibrant form of
// its time picker (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android
// Open Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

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
// With Material 3 Expressive the hours and the minutes fade into each other when the other ones are
// chosen, by the default effects spring of the motion scheme, which bends when it turns round
// (TimePicker.kt:3293-3308): both are there meanwhile, those that go below, each with its part on the
// selector. Without a graphics card the ones that go have no other color under the selector. The spring
// is made with the first such fade; a dial of Material 3 has none.
//
// It has nothing for assistive technology and takes no focus, as in the source (T:1692, 3077): the
// hour and the minute above it have the value.
TimeDial {
    id: root

    readonly property textStyle numberStyle: root.Theme.textTheme.bodyLarge.clampTextScale(2) // T:1510, G:149
    readonly property colorScheme colors: root.Theme.colorScheme
    readonly property bool expressive: root.Theme.styleVariant === Theme.Material3Expressive
    // G:109-111, 139-146, 114-116; TimePicker.kt:684-709
    property color dialColor: root.expressive ? root.colors.surfaceContainerLowest : root.colors.surfaceContainerHighest
    property color numberColor: root.colors.onSurface
    property color chosenNumberColor: root.colors.onPrimary
    // Of its hand and of the middle too
    property color selectorColor: root.colors.primary
    readonly property bool cuts: root.GraphicsInfo.api !== GraphicsInfo.Software

    // The parts, for measuring and tests
    readonly property Rectangle circleItem: circle
    readonly property Rectangle selectorItem: selectorCircle
    readonly property Rectangle handItem: hand
    readonly property Rectangle dotItem: dot
    // What covers the selector's part of the numbers
    readonly property Item coverItem: cover

    // How much of the minutes is there and not of the hours, 0 to 1, and which numbers go
    property SpringMotion fade: null
    readonly property bool fading: root.fade !== null && root.fade.running
    readonly property bool minutes: root.model.mode === TimePickerModel.Minute
    readonly property real shown: root.fading ? Math.max(0, Math.min(1, root.minutes ? root.fade.value : 1 - root.fade.value)) : 1
    // The separator is read so that another locale or format writes them anew
    readonly property list<string> leaving: root.fading && root.model.separator !== "" ? root.model.numbersOf(root.minutes ? TimePickerModel.Hour : TimePickerModel.Minute) : []

    function leavingNumberItem(index: int): Label {
        return leavingNumbers.itemAt(index) as Label;
    }

    function fadeNumbers(): void {
        if (!root.expressive && !root.fading)
            return;
        const end = root.minutes ? 1 : 0;
        if (!root.model.seen(root)) {
            if (root.fading)
                root.fade.value = end;
            return;
        }
        if (root.fade === null)
            root.fade = SpringParts.motion.createObject(root) as SpringMotion;
        if (!root.fading)
            root.fade.value = 1 - end;
        if (root.expressive)
            root.fade.spring = Springs.spring(root.Theme.motionScheme, Springs.DefaultEffects);
        root.fade.animateTo(end);
    }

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
        property int count: root.model.numbers.length
        readonly property point place: root.dialRadius > 0 && number.count > 0 ? root.numberPlace(number.index, number.count) : Qt.point(0, 0)

        Accessible.ignored: true
        text: number.modelData
        textFormat: Text.PlainText
        font: root.numberStyle.font
        lineHeight: root.numberStyle.pixelLineHeight
    }

    Connections {
        target: root.model

        function onModeChanged(): void {
            root.fadeNumbers();
        }

        // reset() goes there without a way
        function onBegunAgain(): void {
            if (root.fading)
                root.fade.value = root.minutes ? 1 : 0;
        }
    }

    Rectangle {
        id: circle

        x: root.middle.x - root.dialRadius
        y: root.middle.y - root.dialRadius
        width: 2 * root.dialRadius
        height: circle.width
        radius: root.dialRadius
        antialiasing: true
        color: root.dialColor
    }

    Repeater {
        id: leavingNumbers

        model: root.leaving

        delegate: Number {
            id: gone

            count: root.leaving.length
            x: gone.place.x - gone.width / 2
            y: gone.place.y - gone.height / 2
            opacity: 1 - root.shown
            color: root.numberColor
        }
    }

    Repeater {
        id: numbers

        model: root.model.numbers

        delegate: Number {
            id: plain

            x: plain.place.x - plain.width / 2
            y: plain.place.y - plain.height / 2
            opacity: root.shown
            color: root.numberColor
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
        color: root.selectorColor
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
        color: root.selectorColor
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
        color: root.selectorColor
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
        color: root.chosenNumberColor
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
            model: root.cuts ? root.leaving : []

            delegate: Number {
                id: coveredBefore

                count: root.leaving.length
                x: coveredBefore.place.x - chosen.x - coveredBefore.width / 2
                y: coveredBefore.place.y - chosen.y - coveredBefore.height / 2
                opacity: 1 - root.shown
                color: root.chosenNumberColor
            }
        }

        Repeater {
            id: chosenNumbers

            model: root.model.numbers

            delegate: Number {
                id: covered

                x: covered.place.x - chosen.x - covered.width / 2
                y: covered.place.y - chosen.y - covered.height / 2
                visible: root.cuts || root.coveredNumber === covered.index
                opacity: root.shown
                color: root.chosenNumberColor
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
