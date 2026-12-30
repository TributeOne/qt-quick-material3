// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the hour and the minute above
// the dial of its time picker (time_picker.dart, _DialHourControl, _DialMinuteControl and
// _DialTimeSelectorControl).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The look of Material 3 Expressive is derived from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the vibrant form of
// its time picker (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android
// Open Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The hour or the minute of a TimePicker, a tap on which shows it on the dial. Not for apps. Short
// references: T time_picker.dart, G generated/time_picker_defaults_m3.g.dart, K TimePicker.kt.
//
// For assistive technology it is a spin box with a value that goes up and down, as in the source
// (T:441-451, 550-560), and a press of it does what a tap does: the source gives a tap no name there
// (excludeSemantics), and a screen reader's double tap is a touch in the middle. The keyboard only
// presses it, there as here; the arrow keys do nothing (T:384-391).
//
// With Material 3 Expressive it has the fill of the dial, and what is selected a border and the color of
// it (K:684-709, 3114-3121).
T.AbstractButton {
    id: control

    required property TimePickerModel model
    // TimePickerModel.Hour or Minute
    required property int part

    readonly property bool selected: control.model.mode === control.part
    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive
    readonly property TimePickerBox box: control.background as TimePickerBox
    readonly property Label numberItem: label
    // TextScaler.noScaling (T:387-389), G:269-276
    readonly property textStyle numberStyle: control.Theme.textTheme.displayLarge.clampTextScale(1, 1)

    // What Qt's accessibility reads of a spin box, and writes: another value is chosen as by the
    // steps, an hour of twelve in its half of the day, and one that is none of these does nothing
    property int value
    readonly property int shownValue: control.part === TimePickerModel.Hour ? control.model.shownHour : control.model.minute
    readonly property int from: control.part === TimePickerModel.Hour && control.model.twelveHour ? 1 : 0
    readonly property int to: control.part === TimePickerModel.Minute ? 59 : control.model.twelveHour ? 12 : 23
    readonly property int stepSize: 1

    implicitWidth: 96 // G:210
    implicitHeight: 80
    // The keyboard gives the focus, a tap does not, as with every InkWell of the source
    focusPolicy: Qt.TabFocus
    text: control.part === TimePickerModel.Hour ? control.model.hourText : control.model.minuteText

    Accessible.role: Accessible.SpinBox
    // material_localizations.dart:1233, 1236
    Accessible.name: control.part === TimePickerModel.Hour ? qsTr("Select hours") : qsTr("Select minutes")
    Accessible.onIncreaseAction: control.model.step(control.part, 1)
    Accessible.onDecreaseAction: control.model.step(control.part, -1)
    Accessible.onPressAction: control.click()

    Keys.onPressed: event => control.box.tapDown.notePress(event)
    Keys.onReturnPressed: event => control.press(event)
    Keys.onEnterPressed: event => control.press(event)

    // A key that is held is one tap (flutter: widgets/app.dart:1265-1267, 1346-1348)
    function press(event: KeyEvent): void {
        if (!event.isAutoRepeat)
            control.click();
    }

    onValueChanged: {
        if (control.value !== control.shownValue && control.value >= control.from && control.value <= control.to)
            control.model.step(control.part, control.value - control.shownValue);
        if (control.value === control.shownValue)
            control.model.tellValue(control, control.value);
        else
            // comes here again
            control.value = control.shownValue;
    }
    onReleased: ComposedText.commit()
    onClicked: control.model.mode = control.part

    Binding on value {
        value: control.shownValue
    }

    HoverSensor {
        id: sensor
    }

    background: TimePickerBox {
        control: control
        hovered: sensor.hovered
        // G:177-206
        radius: control.expressive ? 16 : 8 // K:743
        outlined: control.expressive && control.selected
        outlineWidth: 2
        outlineColor: control.Theme.colorScheme.primary
        color: control.expressive ? control.Theme.colorScheme.surfaceContainerLowest : control.selected ? control.Theme.colorScheme.primaryContainer : control.Theme.colorScheme.surfaceContainerHighest
    }

    contentItem: Item {
        Label {
            id: label

            Accessible.ignored: true
            x: (parent.width - label.width) / 2
            y: (parent.height - label.height) / 2
            text: control.text
            textFormat: Text.PlainText
            font: control.numberStyle.font
            lineHeight: control.numberStyle.pixelLineHeight
            // G:239-266
            color: control.selected ? (control.expressive ? control.Theme.colorScheme.primary : control.Theme.colorScheme.onPrimaryContainer) : control.Theme.colorScheme.onSurface
        }
    }
}
