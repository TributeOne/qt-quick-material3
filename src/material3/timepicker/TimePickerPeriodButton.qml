// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): AM or PM of its time picker
// (time_picker.dart, _AmPmButton).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// AM or PM of a TimePicker, one half of a TimePickerPeriod. Not for apps. Its box is smaller than
// the button by the insets, so that the button is 48 high; a tap beside the box counts (T:803-816, 942-970).
// Short references: T time_picker.dart, G generated/time_picker_defaults_m3.g.dart.
T.AbstractButton {
    id: control

    required property TimePickerModel model
    // PM, else AM
    required property bool later

    readonly property bool selected: control.model.pm === control.later
    readonly property TimePickerBox box: control.background as TimePickerBox
    readonly property Label labelItem: label
    // T:795, G:103-106
    readonly property textStyle labelStyle: control.Theme.textTheme.titleMedium.clampTextScale(2)

    // The corners of the box
    property real topLeftRadius: 0
    property real topRightRadius: 0
    property real bottomLeftRadius: 0
    property real bottomRightRadius: 0

    focusPolicy: Qt.TabFocus
    text: control.later ? control.model.pmText : control.model.amText
    topPadding: control.topInset
    bottomPadding: control.bottomInset

    // One of two of a group, selected on iOS and checked elsewhere (T:797-802)
    Accessible.role: Accessible.Button
    Accessible.name: control.text
    Accessible.selectable: true
    Accessible.selected: control.selected
    Accessible.checkable: tellsChecked.checkable
    Accessible.checked: tellsChecked.checked
    Accessible.onCheckableChanged: tellsChecked.keep(control.selected)
    Accessible.onCheckedChanged: tellsChecked.keep(control.selected)

    Keys.onPressed: event => control.box.tapDown.notePress(event)
    Keys.onReturnPressed: event => control.press(event)
    Keys.onEnterPressed: event => control.press(event)

    // As on a TimePickerNumber
    function press(event: KeyEvent): void {
        if (!event.isAutoRepeat)
            control.click();
    }

    onReleased: ComposedText.commit()
    onClicked: control.model.choosePeriod(control.later)

    TellsChecked {
        id: tellsChecked

        control: control
        selected: control.selected
    }

    HoverSensor {
        id: sensor
    }

    background: TimePickerBox {
        control: control
        hovered: sensor.hovered
        outlined: true
        topLeftRadius: control.topLeftRadius
        topRightRadius: control.topRightRadius
        bottomLeftRadius: control.bottomLeftRadius
        bottomRightRadius: control.bottomRightRadius
        color: control.selected ? control.Theme.colorScheme.tertiaryContainer : "#00000000" // G:40-50
    }

    contentItem: Item {
        // A text that is too large begins at the top and is cut at the box (Clip.antiAlias, T:806)
        clip: label.implicitWidth > width || label.implicitHeight > height

        Label {
            id: label

            Accessible.ignored: true
            x: (parent.width - label.width) / 2
            y: (parent.height - label.height) / 2
            width: Math.min(label.implicitWidth, parent.width)
            height: Math.min(label.implicitHeight, parent.height)
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignLeft
            text: control.text
            textFormat: Text.PlainText
            font: control.labelStyle.font
            lineHeight: control.labelStyle.pixelLineHeight
            color: control.selected ? control.Theme.colorScheme.onTertiaryContainer : control.Theme.colorScheme.onSurfaceVariant // G:75-101
        }
    }
}
