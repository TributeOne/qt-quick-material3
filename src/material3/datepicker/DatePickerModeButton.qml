// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the button of its CalendarDatePicker that
// shows the month and changes the mode (calendar_date_picker.dart, _DatePickerModeToggleButton).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The title of a CalendarDatePicker with its arrow, a tap on which shows the years or the days
// again. Not for apps. Its ink is that of an InkWell without colors of its own, as in the source
// (calendar_date_picker.dart:595), and fills the button. Short reference: C
// calendar_date_picker.dart.
T.AbstractButton {
    id: control

    // Whether the years are shown
    property bool open: false

    readonly property Label titleItem: title
    readonly property Icon arrowItem: arrow
    // _kModeToggleButtonMaxScaleFactor (C:62), generated/date_picker_defaults_m3.g.dart:35-36
    readonly property textStyle titleStyle: control.Theme.textTheme.titleSmall.clampTextScale(2)
    readonly property color contentColor: Qt.rgba(control.Theme.colorScheme.onSurface.r, control.Theme.colorScheme.onSurface.g, control.Theme.colorScheme.onSurface.b, 0.6)

    implicitWidth: 16 + title.implicitWidth + arrow.width
    implicitHeight: 52 // C:52
    leftPadding: 8 // C:598
    rightPadding: 8
    // The keyboard gives the focus, a tap does not, as with every InkWell of the source
    focusPolicy: Qt.TabFocus

    Accessible.role: Accessible.Button
    // The label and the text in it make one name (C:588-592)
    Accessible.name: qsTr("Select year") + "\n" + control.text
    // Qt Quick has no expanded state for assistive technology, so it is text (ExpansionTile)
    Accessible.description: control.open ? qsTr("Expanded") : qsTr("Collapsed")

    // As on a day (DatePickerDay)
    Keys.onReturnPressed: event => control.press(event)
    Keys.onEnterPressed: event => control.press(event)

    function press(event: KeyEvent): void {
        if (!event.isAutoRepeat)
            control.click();
    }

    onReleased: ComposedText.commit()

    // An AnimationController of 200 ms, straight, which turns round where it is (C:546-565)
    onOpenChanged: {
        turn.stop();
        turn.to = control.open ? 180 : 0;
        turn.duration = 200 * Math.abs(turn.to - arrow.rotation) / 180;
        turn.start();
    }
    Component.onCompleted: {
        turn.stop();
        arrow.rotation = control.open ? 180 : 0;
    }

    NumberAnimation {
        id: turn

        property: "rotation"
        target: arrow
    }

    HoverSensor {
        id: sensor
    }

    background: ListTileSurface {
        control: control
        hovered: sensor.hovered
    }

    contentItem: Item {
        Label {
            id: title

            Accessible.ignored: true
            x: control.mirrored ? parent.width - title.width : 0
            y: (parent.height - title.height) / 2
            width: Math.min(title.implicitWidth, Math.max(0, parent.width - arrow.width))
            text: control.text
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font: control.titleStyle.font
            lineHeight: control.titleStyle.pixelLineHeight
            color: control.contentColor
        }

        Icon {
            id: arrow

            x: control.mirrored ? title.x - arrow.width : title.width
            y: (parent.height - arrow.height) / 2
            name: "arrow_drop_down" // C:610
            color: control.contentColor
        }
    }
}
