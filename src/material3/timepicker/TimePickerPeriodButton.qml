// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): AM or PM of its time picker
// (time_picker.dart, _AmPmButton).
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

// AM or PM of a TimePicker, one half of a TimePickerPeriod. Not for apps. Its box is smaller than
// the button by the insets, so that the button is 48 high; a tap beside the box counts (T:803-816, 942-970).
// Short references: T time_picker.dart, G generated/time_picker_defaults_m3.g.dart, K TimePicker.kt.
//
// With Material 3 Expressive it is a toggle button of Compose (K:2995-3022): a circle by its corners,
// and a radius of 12 while it is pressed or selected, the way between the two by the fast spatial
// spring of the motion scheme (ToggleButton.kt:176-181, 1699-1720). A way that turns round begins from
// rest there (buttons/cornershapemotion.h says why), and so it does here; the end of a press that
// selects is no turn. The colors change at once. The spring is made with the first such way; a button of
// Material 3 has none. A way that began with it ends with it, also when the theme has gone back.
T.AbstractButton {
    id: control

    required property TimePickerModel model
    // PM, else AM
    required property bool later

    readonly property bool selected: control.model.pm === control.later
    readonly property TimePickerBox box: control.background as TimePickerBox
    readonly property Label labelItem: label
    readonly property bool expressive: control.Theme.styleVariant === Theme.Material3Expressive
    // T:795, G:103-106; bold when it is selected (K:2855-2890), which the emphasized style is
    readonly property textStyle labelStyle: (control.expressive && control.selected ? control.Theme.textTheme.titleMediumEmphasized : control.Theme.textTheme.titleMedium).clampTextScale(2)

    // With Material 3 Expressive: whether the corners go to 12 or to a circle, the share of the circle
    // on the way, 1 all of it, and the radius of the four (K:3005-3010)
    readonly property bool squared: control.down || control.selected
    property SpringMotion roundness: null
    readonly property real corner: {
        const half = Math.min(control.box.width, control.box.height) / 2;
        const share = control.roundness !== null && control.roundness.running ? control.roundness.value : control.squared ? 0 : 1;
        return Math.max(0, Math.min(half, 12 + (half - 12) * share));
    }
    readonly property bool drawsCorner: control.expressive || (control.roundness !== null && control.roundness.running)
    // Whether the button is made: what is selected at first has its corners without a way
    property bool made: false
    // Where the way turned last, and how fast it was
    property real turnedAt: 0
    property real turnedVelocity: 0

    function goToShape(): void {
        const onTheWay = control.roundness !== null && control.roundness.running;
        if (!control.made || (!control.expressive && !onTheWay))
            return;
        const end = control.squared ? 0 : 1;
        if (!control.model.seen(control)) {
            if (onTheWay)
                control.roundness.value = end;
            return;
        }
        if (control.roundness === null)
            control.roundness = SpringParts.motion.createObject(control) as SpringMotion;
        const spring = control.roundness;
        if (!onTheWay)
            spring.value = 1 - end;
        // Back in the same moment, as when a press ends and selects: the way before goes on
        const velocity = onTheWay && spring.value === control.turnedAt ? control.turnedVelocity : 0;
        control.turnedAt = spring.value;
        control.turnedVelocity = spring.velocity;
        if (control.expressive)
            spring.spring = Springs.spring(control.Theme.motionScheme, Springs.FastSpatial);
        spring.animateTo(end, velocity);
    }

    onSquaredChanged: control.goToShape()
    Component.onCompleted: control.made = true

    // The corners of the box with Material 3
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
        outlined: !control.expressive
        topLeftRadius: control.drawsCorner ? control.corner : control.topLeftRadius
        topRightRadius: control.drawsCorner ? control.corner : control.topRightRadius
        bottomLeftRadius: control.drawsCorner ? control.corner : control.bottomLeftRadius
        bottomRightRadius: control.drawsCorner ? control.corner : control.bottomRightRadius
        // G:40-50; K:684-709
        color: control.expressive ? (control.selected ? control.Theme.colorScheme.primaryContainer : control.Theme.colorScheme.surfaceContainerLowest) : control.selected ? control.Theme.colorScheme.tertiaryContainer : "#00000000"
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
            color: control.selected ? (control.expressive ? control.Theme.colorScheme.onPrimaryContainer : control.Theme.colorScheme.onTertiaryContainer) : control.Theme.colorScheme.onSurfaceVariant // G:75-101
        }
    }
}
