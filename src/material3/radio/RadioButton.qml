// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Radio (radio.dart) with the defaults of Material 3
// (generated/radio_defaults_m3.g.dart), on the framework's RawRadio, RadioGroup and
// ToggleableStateMixin (Flutter 3.47.9, https://github.com/flutter/flutter:
// widgets/raw_radio.dart, widgets/radio_group.dart, widgets/toggleable.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's RadioButton: the source's Radio (radio.dart:96).
//
// There are two ways to choose. Qt's: the buttons with one parent, or those with one
// ButtonGroup.group, let one of them be checked, and a tap checks another one; toggled() is the
// source's onChanged. Or the app's model chooses:
//
//     RadioButton {
//         required property int index
//
//         text: qsTr("Choice %1").arg(index)
//         checkable: false
//         autoExclusive: false
//         checked: settings.choice === index
//         onClicked: settings.askFor(index)
//     }
//
// Then a tap only asks, with clicked(), and the dot moves when checked does, which may be later
// or never. The button never sets checked itself, so the binding stays. clicked() also comes
// from a tap on the chosen button, as with every button of Qt; the source's onChanged does not.
//
// The keyboard is that of the source's RadioGroup (flutter 3.47.9: widgets/radio_group.dart),
// see radiochoice.h: in a group the arrow keys choose the next or the previous button and give
// it the focus, around the ends, and the Tab key stops once, at the chosen one or at the first.
// Space, Return and Enter choose the button with the focus. A group is that of
// ButtonGroup.group, or the autoExclusive buttons of one parent. Where the app's model chooses
// there is none without a ButtonGroup.group: every button is a stop then and the arrow keys do
// nothing; with one, an arrow key asks with clicked() as a tap does and moves the focus. A
// ButtonGroup that has its buttons by its list buttons is not seen by them: they are a group by
// their parent, as without it.
//
// The control is the source's box: 48 by 48 where Theme.tapTargetSize is Theme.Padded (ios,
// android), 32 by 32 on the desktop (RadioIndicator.qml). The source's Radio has no label; text
// is not drawn and names the control for assistive technology, which is told that it is a radio
// button and whether it is checked, in both ways to choose. What is drawn, the dot on its way
// and the radial reaction of a hover, the focus and a press: RadioIndicator.qml.
//
// Known deviations from the source: those of CheckBox about hover, focus and Space (see
// CheckBox.qml), and in a group whose chosen button is disabled the Tab key stops at the first
// one that is not (radiochoice.h).
//
// Not ported: toggleable, activeColor, fillColor, focusColor, hoverColor, overlayColor,
// splashRadius, backgroundColor, side, innerRadius, materialTapTargetSize and visualDensity of
// the widget, mouseCursor, the theme (RadioTheme), the adaptive constructor.
T.RadioButton {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitIndicatorHeight + topPadding + bottomPadding)

    // The template says this itself only while an assistive technology is listening, and then
    // that a button is not checkable where the app's model chooses: iOS and macOS say whether
    // one is checked only of one that is
    // (on iOS it is told otherwise: RadioChoice.toldAsSelected)
    Accessible.role: choice.toldAsSelected ? Accessible.Button : Accessible.RadioButton
    Accessible.name: control.text
    Accessible.selected: choice.toldAsSelected && control.checked
    Accessible.checkable: !choice.toldAsSelected
    Accessible.checked: control.checked
    Accessible.onCheckableChanged: {
        if (control.Accessible.checkable === choice.toldAsSelected)
            control.Accessible.checkable = !choice.toldAsSelected;
    }

    // The keyboard gives the focus, a tap or a click does not, as in the source (flutter
    // 3.47.9: widgets/toggleable.dart:378-389). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before toggled() and clicked()
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }
    Keys.onPressed: event => {
        if (choice.takesKey(event.key, event.modifiers))
            event.accepted = true;
    }

    RadioChoice {
        id: choice

        button: control
        group: control.T.ButtonGroup.group
        onToldAsSelectedChanged: control.Accessible.checkable = !choice.toldAsSelected
    }

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    indicator: RadioIndicator {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        checked: control.checked
        padded: control.Theme.tapTargetSize === Theme.Padded
        hovered: sensor.hovered
        focused: control.visualFocus
        pressed: control.pressed
    }
}
