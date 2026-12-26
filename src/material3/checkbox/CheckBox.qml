// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its Checkbox (checkbox.dart) with the defaults of
// Material 3 (generated/checkbox_defaults_m3.g.dart), on the framework's
// ToggleableStateMixin (Flutter 3.47.9, https://github.com/flutter/flutter:
// widgets/toggleable.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's CheckBox: the source's Checkbox (checkbox.dart:83).
//
// From Qt (QtQuick.Templates.CheckBox): checked and checkState (the source's value, with
// Qt.PartiallyChecked for null), tristate, toggled() and clicked() (its onChanged, after
// the user changed it; the template emits no toggled() for a tristate check box, only
// clicked()), enabled (false is the source's onChanged null). A tap, Space, Return and
// Enter change the value in the source's order: unchecked to checked, checked to
// unchecked or, when tristate, to partially checked, partially checked to unchecked
// (flutter 3.47.9: widgets/toggleable.dart:237-250); for a tristate check box that is the
// style's nextCheckState, which an app may replace. Return and Enter are the source's
// ActivateIntent as Space is (flutter 3.47.9: widgets/toggleable.dart:117,
// widgets/app.dart:1265-1267).
// isError is the source's: the error colors (generated/checkbox_defaults_m3.g.dart:31,
// 57, 76, 87-97).
//
// The control is the source's box: 48 by 48 where Theme.tapTargetSize is Theme.Padded
// (ios, android), 40 by 40 where it is Theme.ShrinkWrap (the desktop) (checkbox.dart:
// 549-559, generated/checkbox_defaults_m3.g.dart:127, 130), with the box of 18 in its
// middle. The source's Checkbox has no label; text is not drawn and names the control for
// assistive technology, which also gets the checked and the mixed state
// (checkbox.dart:650-653). What is drawn, the toggle animation and the radial reaction of
// a hover, the focus and a press: CheckBoxIndicator.qml.
//
// Known deviations from the source: hover is a mouse's only (HoverSensor), as the
// source's mouse region has it; the focused state is the control's visualFocus. Space
// shows the press's reaction while it is held, where the source's ActivateIntent shows
// none. A mouse's hover shows on every platform. The source shows it only in the
// traditional focus highlight mode (flutter 3.47.9: widgets/actions.dart:1270-1280,
// 1333-1334, through widgets/toggleable.dart:378-385), which starts as touch on ios and
// android unless a mouse is connected when it is first read, turns to touch with every
// touch and to traditional with every key event, and never changes with the mouse
// (widgets/focus_manager.dart:2191-2238, 2373-2393): on ios a check box shows no hover
// until a key was pressed. The style has no such mode; only the toggleables depend on it
// (an InkWell's hover does not, ink_well.dart:1379-1395), so it is to be revisited when
// the hover of Switch, Radio or Slider is ported.
//
// Not ported: activeColor, fillColor, checkColor, focusColor, hoverColor, overlayColor,
// splashRadius, side, shape, markInsets, materialTapTargetSize and visualDensity of the
// widget, mouseCursor, semanticLabel, the theme (CheckboxTheme), the adaptive constructor.
T.CheckBox {
    id: control

    // The source's isError
    property bool isError: false

    // The source's order (flutter 3.47.9: widgets/toggleable.dart:241-248): unchecked to
    // checked, checked to partially checked when tristate, else to unchecked, partially
    // checked to unchecked
    function sourceNextCheckState(): int {
        if (control.checkState === Qt.Unchecked)
            return Qt.Checked;
        if (control.checkState === Qt.Checked && control.tristate)
            return Qt.PartiallyChecked;
        return Qt.Unchecked;
    }

    // Where Qt's order differs, for a tristate check box (Qt goes from unchecked to
    // partially checked), nextCheckState is the source's. It is not set before: with a
    // nextCheckState function, the template does not emit toggled(), which it does for a
    // check box that is not tristate (Qt 6.11.3); it does not for a tristate one in any
    // case. Once set, it stays.
    function takeSourceOrder() {
        if (control.tristate && control.nextCheckState === undefined)
            control.nextCheckState = control.sourceNextCheckState;
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitIndicatorHeight + topPadding + bottomPadding)

    // The template says this itself only while an assistive technology is listening;
    // checked is value ?? false, mixed the null of a tristate check box
    // (checkbox.dart:650-653)
    Accessible.name: control.text
    Accessible.checkable: true
    Accessible.checked: control.checkState === Qt.Checked
    Accessible.checkStateMixed: control.tristate && control.checkState === Qt.PartiallyChecked

    // takeSourceOrder() above
    onTristateChanged: control.takeSourceOrder()
    Component.onCompleted: control.takeSourceOrder()

    // The keyboard gives the focus, a tap or a click does not, as in the source
    // (flutter 3.47.9: widgets/toggleable.dart:378-389). So a text field keeps it, and the on-screen
    // keyboard stays. The template takes it on every platform but macOS (Qt 6.11.3:
    // qquickabstractbutton.cpp:101-105).
    focusPolicy: Qt.TabFocus
    // A word still being composed is in a text field's text before toggled()
    // (textfield/composedtext.h)
    onPressedChanged: {
        if (!control.pressed)
            ComposedText.commit();
    }

    // Return and Enter toggle it as Space does, which comes from the template: the source's
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    indicator: CheckBoxIndicator {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        checkState: control.checkState
        isError: control.isError
        // generated/checkbox_defaults_m3.g.dart:127; checkbox.dart:549-559
        padded: control.Theme.tapTargetSize === Theme.Padded
        hovered: sensor.hovered
        focused: control.visualFocus
        pressed: control.pressed
    }
}
