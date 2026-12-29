// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the InkWell and the TableRowInkWell in
// its DataTable (data_table.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// What takes the taps on a heading that sorts, on a row that reacts and on a cell that has taps of
// its own. Not for apps: DataTablePart makes it as a child, below what is in the heading, the row
// or the cell, so that a button of the app in a cell gets its own.
T.AbstractButton {
    id: control

    required property DataTablePart part

    readonly property DataRow row: control.part as DataRow
    // The press became a long one: no tap any more
    property bool held: false
    // It is the second one of a double tap
    property bool second: false
    // It is none of a pointer: a tap at once, without a long press, a second tap or pressed(), as
    // simulateTap() (ink_well.dart:940-943)
    property bool simulated: false
    // The sensor watches the whole part, also below what lies in it
    readonly property bool mouseHovered: sensor.hovered && !control.part.hoverTaken

    // The names of the cells for the row they are in
    function cellNames(): string {
        const names = [];
        for (const child of control.row.children) {
            const cell = child as DataCell;
            if (cell?.placed && cell.Accessible.name !== "")
                names.push(cell.Accessible.name);
        }
        return names.join(", ");
    }

    // An app may do away with the table in each signal of a part. A Loader ends the functions of
    // this button at once and deletes it later, so what comes after the first of several signals
    // calls the part alone, which is of C++.
    //
    // A press that could have been the second one and is none: the first was a tap (flutter:
    // gestures/multitap.dart:290-304, 312-326)
    function hold(): void {
        const part = control.part;
        const first = control.second;
        control.held = true;
        control.second = false;
        part.tapCancel();
        if (first)
            part.tapLate();
        part.longPress();
    }

    function simulateTap(): void {
        if (!control.enabled)
            return;
        control.simulated = true;
        control.click();
    }

    // The template takes the key; one that repeats presses again and again
    function pressByKey(event: KeyEvent): void {
        control.simulated = control.simulated || !control.down;
        event.accepted = false;
    }

    z: -1
    width: control.part.width
    height: control.part.height
    // one that does not react any more has no hover and no focus either (ink_well.dart:1001-1016)
    enabled: control.part.interactive
    visible: control.part.interactive
    // The keyboard gives the focus, a tap does not, as an InkWell of the source
    focusPolicy: Qt.TabFocus

    Accessible.role: control.row ? Accessible.Button : control.part.Accessible.role
    Accessible.name: control.row ? control.cellNames() : control.part.Accessible.name
    Accessible.selectable: control.row?.selectable ?? false
    Accessible.selected: control.row?.selected ?? false
    Accessible.onPressAction: control.simulateTap()

    Keys.onSpacePressed: event => control.pressByKey(event)
    Keys.onSelectPressed: event => control.pressByKey(event)
    Keys.onReturnPressed: control.simulateTap()
    Keys.onEnterPressed: control.simulateTap()

    onMouseHoveredChanged: control.part.hovered = control.mouseHovered
    onPressed: {
        if (control.simulated)
            return;
        control.held = false;
        control.second = secondTap.running;
        secondTap.stop();
        if (control.part.takesLongPress(control.pressX))
            longPress.start();
        control.part.tapDown();
    }
    onDownChanged: {
        if (!control.down)
            longPress.stop();
    }
    // A word still being composed is in a text field's text before the handler runs
    // (textfield/composedtext.h)
    onReleased: ComposedText.commit()
    onCanceled: {
        if (control.simulated) {
            control.simulated = false;
            return;
        }
        const part = control.part;
        const first = control.second;
        const held = control.held;
        control.held = false;
        control.second = false;
        if (!held)
            part.tapCancel();
        if (first)
            part.tapLate();
    }
    onClicked: {
        if (control.simulated) {
            control.simulated = false;
            control.part.tap();
        } else if (control.held) {
            control.held = false;
        } else if (control.second) {
            control.second = false;
            control.part.doubleTap();
        } else if (control.part.tellsDoubleTap) {
            secondTap.start();
        } else {
            control.part.tap();
        }
    }

    Timer {
        id: longPress

        interval: 500 // kLongPressTimeout (flutter: gestures/constants.dart:29)
        onTriggered: control.hold()
    }

    Timer {
        id: secondTap

        interval: 300 // kDoubleTapTimeout (flutter: gestures/constants.dart:35)
        onTriggered: control.part.tapLate()
    }

    HoverSensor {
        id: sensor

        target: control.part
    }
}
