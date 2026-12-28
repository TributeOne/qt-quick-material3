// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its RangeSlider (range_slider.dart) with its default
// look (range_slider.dart:763-766, 2274-2346).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The style's RangeSlider: the source's RangeSlider (range_slider.dart:130).
//
//     RangeSlider {
//         id: year
//
//         Accessible.name: qsTr("Year")
//         from: 1960
//         to: 2030
//         first.value: 1990
//         second.value: 2010
//         stepSize: 1
//         startLabel: year.first.value
//         endLabel: year.second.value
//         onChangeEnded: library.filter(year.first.value, year.second.value)
//     }
//
// The range, the two values, live, pressed and moved() of each side are those of Qt's
// RangeSlider, and setValues() sets both values at once. What Slider.qml says of stepSize, of
// a mouse and a finger, of a scroller, and of values that an app sets during a drag applies
// here too.
//
// A press takes the nearer thumb. Where both are within 24 pixels it takes none until it moves
// sideways: the direction decides then (range_slider.dart:717-754). During a drag the thumbs of
// a slider without steps stay 8 pixels apart (:1150-1151, 2345); with steps they may meet. The
// thumb that was changed last lies above the other.
//
// changeStarted() and changeEnded() are the source's onChangeStart and onChangeEnd: each comes
// once for a tap or a drag, the first before a value changes, the other last of all, also when
// the gesture was taken away. As in the source (:616-631, 2157-2181) a step of a key or of an
// assistive technology tells neither, unlike that of a Slider: first.moved() and
// second.moved() tell each change.
//
// startLabel and endLabel are the source's RangeLabels: texts for the two values, shown in the
// value indicators above the thumbs of a slider with steps while one is dragged, at least for
// 500 ms. They do not show for the focus, unlike that of a Slider (range_slider.dart:1908-1912).
//
// Each thumb has the focus of the keyboard for itself: Tab goes from the first to the second.
// A press gives the focus to its thumb, as in the source (:1537-1543) and unlike a Slider, so a
// text field loses it.
//
// The look is the source's default. Its Slider has the colors of Material 3 of 2023 by
// default, its RangeSlider has not: it takes those of Material 2 (:763-766), a paler inactive
// track among them, with the colors of the theme.
//
// Left out: the look of year2023: false; vertical sliders (orientation); the shapes and colors
// of SliderTheme, its thumbSelector and minThumbSeparation; padding; the editing by a remote
// control (NavigationMode.directional). With from and to the same the source's slider is
// disabled; here the app says so. With from above to the range runs the other way, as that of
// Qt's RangeSlider, where the source wants min <= max (:185).
//
// Assistive technology finds two sliders with the name of the control and gets each value as a
// number: Qt has no text for the value of a slider, where the source gives a percentage
// (:2055-2155).
T.RangeSlider {
    id: control

    property string startLabel
    property string endLabel

    // For measuring and tests. The value indicators are null until they are first shown.
    readonly property Item trackItem: control.background
    readonly property Item firstThumbItem: control.first.handle
    readonly property Item secondThumbItem: control.second.handle
    property Item valueIndicatorsItem: null
    readonly property alias motion: core

    signal changeStarted
    signal changeEnded

    // Shows the state of the moment without a way to it: for a slider in a delegate that a
    // list gives to another row
    function settle() {
        core.settle();
    }

    // The source's divisions as the share of one
    readonly property real division: control.stepSize > 0 && control.to !== control.from ? Math.min(1, control.stepSize / Math.abs(control.to - control.from)) : 0

    // _adjustmentUnit (range_slider.dart:1382-1395)
    readonly property real adjustmentUnit: control.Theme.platform === Theme.IOS ? 0.1 : 0.05

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, first.implicitHandleWidth + leftPadding + rightPadding, second.implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, first.implicitHandleHeight + topPadding + bottomPadding, second.implicitHandleHeight + topPadding + bottomPadding)

    // The centers of the thumbs go from 24, the radius of the overlay, to as far from the other
    // end (range_slider_parts.dart:415-458), in a slider with steps half a track height less at
    // each end (range_slider.dart:1490-1507, 1730-1754). The template takes the way of a handle
    // between the paddings for the range, so these are 24 less half of the handle.
    leftPadding: control.division > 0 ? 16 : 14
    rightPadding: control.division > 0 ? 16 : 14

    // The control hands the focus on to a thumb (Qt 6.11.3: QQuickRangeSlider::focusInEvent());
    // that of a press is given in rangeslidermotion.cpp
    focusPolicy: Qt.TabFocus

    snapMode: control.stepSize > 0 ? T.RangeSlider.SnapAlways : T.RangeSlider.NoSnap

    Accessible.role: Accessible.Grouping

    // The four arrows, for the thumb with the focus (range_slider.dart:616-631)
    Keys.onUpPressed: event => event.accepted = core.stepFocused(true, control.adjustmentUnit)
    Keys.onDownPressed: event => event.accepted = core.stepFocused(false, control.adjustmentUnit)
    Keys.onLeftPressed: event => event.accepted = core.stepFocused(control.mirrored, control.adjustmentUnit)
    Keys.onRightPressed: event => event.accepted = core.stepFocused(!control.mirrored, control.adjustmentUnit)

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    RangeSliderMotion {
        id: core

        control: control
        enabled: control.enabled
        firstPosition: control.first.position
        secondPosition: control.second.position
        firstThumb: control.first.handle
        secondThumb: control.second.handle
        division: control.division
        snaps: control.snapMode === T.RangeSlider.SnapAlways
        travelStart: control.leftPadding + (control.first.handle?.width ?? 0) / 2
        travelLength: control.availableWidth - (control.first.handle?.width ?? 0)
        middle: control.height / 2
        mirrored: control.mirrored
        hovered: sensor.hovered
        pointer: sensor.point.position
        colorScheme: control.Theme.colorScheme
        onStarted: control.changeStarted()
        onEnded: control.changeEnded()
        onIndicatorShownChanged: {
            if (core.indicatorShown && control.valueIndicatorsItem === null)
                control.valueIndicatorsItem = indicatorsComponent.createObject(control) as Item;
        }
    }

    // The clock of the slider, as that of a StateLayer: an animation of the scene that runs
    // only while something moves and counts milliseconds
    NumberAnimation {
        target: core
        property: "clock"
        from: 0
        to: 3600000
        duration: 3600000
        loops: Animation.Infinite
        running: core.animating
    }

    Component {
        id: indicatorsComponent

        RangeSliderValueIndicators {
            slider: control
            motion: core
            mirrored: control.mirrored
            startText: control.startLabel
            endText: control.endLabel
        }
    }

    background: RangeSliderTrack {
        motion: core
        mirrored: control.mirrored
        division: control.division
    }

    // The nodes for assistive technology are the thumbs (range_slider.dart:2055-2155)
    first.handle: RangeSliderThumb {
        id: firstThumb

        // For QAccessibleValueInterface, which reads and writes it on the item, with the range
        // that the thumb has
        property alias value: control.first.value

        x: core.firstCenter - width / 2
        z: core.firstOnTop ? 1 : 0
        color: core.thumbColor
        elevation: core.firstElevation
        ringed: core.firstOnTop && Math.abs(core.secondCenter - core.firstCenter) < firstThumb.width

        Accessible.onIncreaseAction: core.step(RangeSliderMotion.FirstThumb, true, control.adjustmentUnit)
        Accessible.onDecreaseAction: core.step(RangeSliderMotion.FirstThumb, false, control.adjustmentUnit)
    }

    second.handle: RangeSliderThumb {
        id: secondThumb

        property alias value: control.second.value

        x: core.secondCenter - width / 2
        z: core.firstOnTop ? 0 : 1
        color: core.thumbColor
        elevation: core.secondElevation
        ringed: !core.firstOnTop && Math.abs(core.secondCenter - core.firstCenter) < secondThumb.width

        Accessible.onIncreaseAction: core.step(RangeSliderMotion.SecondThumb, true, control.adjustmentUnit)
        Accessible.onDecreaseAction: core.step(RangeSliderMotion.SecondThumb, false, control.adjustmentUnit)
    }
}
