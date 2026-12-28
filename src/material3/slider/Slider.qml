// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Slider (slider.dart) with the defaults of
// Material 3 of 2023, which are its default look (slider.dart:801-803, 2188-2267).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Templates as T
import Material3

// The style's Slider: the source's Slider (slider.dart:160).
//
//     Slider {
//         id: volume
//
//         Accessible.name: qsTr("Volume")
//         to: 100
//         stepSize: 1
//         label: Math.round(volume.value)
//         onMoved: player.volume = volume.value
//     }
//
// The range, the value, live, pressed and moved() are those of Qt's Slider. A stepSize makes
// it the source's discrete slider with (to - from) / stepSize divisions: it has tick marks
// where there is room for them, and the thumb goes from step to step, also under the
// pointer, for which snapMode is SnapAlways. The source's slider begins at from and ends at
// to; a range that is no multiple of stepSize has no counterpart there, and with it the last
// step may be short of to.
//
// label is the source's: a text for the value, shown in the value indicator above the thumb
// of a discrete slider while it is dragged, at least for 500 ms, and while it has the focus
// of the keyboard. As in the source (slider.dart:1953-1955) it is also the name for assistive
// technology until an app sets Accessible.name, which a slider with a label needs: the label
// says how much, not of what.
//
// secondaryTrackValue is a second value whose track is drawn beyond the thumb, what is
// buffered of a song for example; NaN is none.
//
// An app that follows every value uses moved(), or value with live. One that acts on the
// last value only, to seek for example, uses changeEnded(), the source's onChangeEnd: it
// comes once after a tap, a drag and each step of a key or a wheel, also when the gesture
// was taken away in the middle of a drag (slider.dart:1161, 1622-1636), and value is then
// what the user saw last, unless the app has written its own in between, as a Binding does
// that is on while the slider is not pressed: such an app keeps the value of moved().
// Nothing is throttled here. moved() of a pointer comes only while the slider is pressed,
// the end of pressed after it, and changeEnded() last. A step is never pressed. A press that
// a list took before it was a tap or a drag changes nothing: pressed goes on and off, and
// nothing else is told.
//
// During a drag the thumb stays with the pointer, also when the app sets another value
// meanwhile, as a player does with its place in the song; the source shows the app's value
// until the next move. value is the app's then, and the pointer's again with the next move
// or the end.
//
// A mouse changes the value at its press. A finger may be meant for the page the slider is
// on: the value changes with the release of a tap, after 100 ms, or when the finger has gone
// 18 pixels sideways, and not if it goes up or down before. See sliderinput.h. A scroller that
// holds a press back before it hands it on delays the slider by that time.
//
// Left out: the look of year2023: false; vertical sliders (orientation); allowedInteraction,
// Slider.adaptive, showValueIndicator, the shapes and colors of SliderTheme.
// A stylus is treated as a mouse. With from and to the same the source's slider is disabled;
// here the app says so.
//
// The value indicator's text follows Theme.textScale up to 1.3 (slider.dart:938-945).
//
// Assistive technology gets the value as a number: Qt has no text for the value of a slider,
// where the source gives a percentage (slider.dart:1970-1984).
T.Slider {
    id: control

    property string label
    property real secondaryTrackValue: NaN

    // For measuring and tests. The overlay and the value indicator are null until they are
    // first shown.
    readonly property Item trackItem: control.background
    readonly property Item thumbItem: control.handle
    readonly property Item overlayItem: (control.background as SliderTrack)?.overlayItem ?? null
    property Item valueIndicatorItem: null
    readonly property alias motion: core

    signal changeEnded

    // Shows the state of the moment without a way to it: for a slider in a delegate that a
    // list gives to another row
    function settle() {
        core.settle();
    }

    // The source's divisions as the share of one
    readonly property real division: control.stepSize > 0 && control.to !== control.from ? Math.min(1, control.stepSize / Math.abs(control.to - control.from)) : 0

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitHandleWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitHandleHeight + topPadding + bottomPadding)

    // The thumb's center goes from 24, the radius of the overlay, to as far from the other
    // end (slider_parts.dart:224-259), in a discrete slider half a track height less at each
    // end (slider.dart:1204-1212, 1901-1919). The template takes the way of the handle
    // between the paddings for the range, so these are 24 less half of the handle.
    leftPadding: control.division > 0 ? 16 : 14
    rightPadding: control.division > 0 ? 16 : 14

    // A press asks for no focus, as in the source, which asks for it for assistive technology
    // only (slider.dart:924, 1995). So a text field keeps it, and the on-screen keyboard
    // stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickslider.cpp:260-264).
    focusPolicy: Qt.TabFocus

    snapMode: control.stepSize > 0 ? T.Slider.SnapAlways : T.Slider.NoSnap

    Accessible.name: control.label
    Accessible.onIncreaseAction: core.step(1, control.adjustmentUnit)
    Accessible.onDecreaseAction: core.step(-1, control.adjustmentUnit)

    // _adjustmentUnit (slider.dart:1472-1485)
    readonly property real adjustmentUnit: control.Theme.platform === Theme.IOS || control.Theme.platform === Theme.MacOS ? 0.1 : 0.05

    // The four arrows (slider.dart:612-618, 708-721). The template knows two of them, steps
    // by 0.1 whatever the range is, and is pressed until the key is let go.
    Keys.onUpPressed: core.step(1, control.adjustmentUnit)
    Keys.onDownPressed: core.step(-1, control.adjustmentUnit)
    Keys.onLeftPressed: core.step(control.mirrored ? 1 : -1, control.adjustmentUnit)
    Keys.onRightPressed: core.step(control.mirrored ? -1 : 1, control.adjustmentUnit)

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    SliderMotion {
        id: core

        control: control
        enabled: control.enabled
        position: control.position
        division: control.division
        snaps: control.snapMode === T.Slider.SnapAlways
        travelStart: control.leftPadding + (control.handle?.width ?? 0) / 2
        travelLength: control.availableWidth - (control.handle?.width ?? 0)
        middle: control.height / 2
        mirrored: control.mirrored
        hovered: sensor.hovered
        pointer: sensor.point.position
        focused: control.visualFocus
        colorScheme: control.Theme.colorScheme
        onEnded: control.changeEnded()
        onIndicatorShownChanged: {
            if (core.indicatorShown && control.valueIndicatorItem === null)
                control.valueIndicatorItem = indicatorComponent.createObject(control) as Item;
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
        id: indicatorComponent

        SliderValueIndicator {
            slider: control
            motion: core
            center: core.thumbCenter
            text: control.label
        }
    }

    background: SliderTrack {
        motion: core
        mirrored: control.mirrored
        division: control.division
        secondaryPosition: isNaN(control.secondaryTrackValue) || control.to === control.from ? -1 : core.snapped((control.secondaryTrackValue - control.from) / (control.to - control.from), control.division)
    }

    handle: SliderThumb {
        x: core.thumbCenter - width / 2
        y: (control.height - height) / 2
        color: core.thumbColor
        elevation: core.elevation
    }
}
