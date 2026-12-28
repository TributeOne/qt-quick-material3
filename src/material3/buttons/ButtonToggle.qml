// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the Semantics its ButtonStyleButton gives a button
// with isSelected (button_style_button.dart:619-623).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// What a FilledButton, an OutlinedButton or an ElevatedButton of Material 3 Expressive that is
// checkable tells assistive technology, and nothing an app uses: a ButtonContainer makes it
// when its button is first such a toggle button (ButtonContainer.needsToggle).
//
// The source's toggle button is a button that is selected or not (Semantics(button: true,
// selected: isSelected), button_style_button.dart:619-623), not a check box, which Qt Quick
// Controls makes of every button that is made checkable (qquickabstractbutton.cpp,
// accessibleRole()). So the role is that of a button, and the selection is told as
// TellsChecked says it for each platform (accessibility/TellsChecked.qml), from here and not
// by bindings of the button, which a button that is never checkable would carry for nothing.
// A button that is no longer checkable is neither selected nor checkable (isSelected: null).
//
// With Theme.Material3 a checkable button is what Qt Quick Controls makes of it. A button
// that comes to that level while this object is there is given back: the role it had when
// this was made, no selection, and checkable and checked as the template has them, which
// writes them itself from then on.
QtObject {
    id: root

    required property ButtonContainer container

    // Whether the button is of the level in which it is a toggle button
    readonly property bool active: root.container.toggles && root.container.expressive

    // Whether the platform is told of checked, and not of selected alone
    // (TellsChecked.qml). A test sets it.
    property bool platformTellsChecked: Qt.platform.os !== "ios"

    // The role Qt Quick Controls gave the button, read before anything is told
    property int plainRole: Accessible.Button
    property bool made: false

    // What TellsChecked is given; written by tell() alone, so that what it writes and what is
    // written here come in one order
    property bool toldCheckable: false
    property bool toldSelected: false

    readonly property TellsChecked tellsChecked: TellsChecked {
        control: root.container.control
        selected: root.toldSelected
        checkable: root.toldCheckable
    }

    // The button's own changes
    readonly property Connections button: Connections {
        function onCheckableChanged() {
            root.tell();
        }

        function onCheckedChanged() {
            root.tell();
        }

        target: root.container.control
    }

    // The template writes its own over checkable and checked (TellsChecked.qml); what it
    // wrote is told with the control's own values, which are there before these change
    readonly property Connections written: Connections {
        function onCheckableChanged() {
            root.tell();
        }

        function onCheckedChanged() {
            root.tell();
        }

        target: root.container.control.Accessible
    }

    function tell(): void {
        if (!root.made)
            return;
        const control = root.container.control;
        const selected = root.active && control.checkable && control.checked;
        root.toldCheckable = root.active && root.platformTellsChecked && control.checkable;
        root.toldSelected = selected;
        const role = root.active ? Accessible.Button : root.plainRole;
        if (control.Accessible.role !== role)
            control.Accessible.role = role;
        if (control.Accessible.selected !== selected)
            control.Accessible.selected = selected;
        if (root.active) {
            root.tellsChecked.keep(selected);
            return;
        }
        if (control.Accessible.checkable !== control.checkable)
            control.Accessible.checkable = control.checkable;
        if (control.Accessible.checked !== control.checked)
            control.Accessible.checked = control.checked;
    }

    onActiveChanged: root.tell()
    onPlatformTellsCheckedChanged: root.tell()
    Component.onCompleted: {
        root.plainRole = root.container.control.Accessible.role;
        root.made = true;
        root.tell();
    }
}
