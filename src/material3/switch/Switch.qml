// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.13.0,
// https://github.com/flutter/packages): its Switch (switch.dart) with the defaults of
// Material 3 (generated/switch_defaults_m3.g.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The style's Switch: the source's Switch (switch.dart:132).
//
// It moves as the source's does (switch.dart:728-874, 1474-1685): toggled, the thumb goes to
// the other side in 300 ms, a little beyond it and back, stretched on its way, and the colors
// change with it. A press that lasts longer than 100 ms, the press timeout, grows the thumb
// and shows a circle around it, the radial reaction; a short tap shows neither. A mouse over
// it and the focus from the keyboard show the circle too. A disabled switch takes no input and
// has the disabled colors of the source (generated/switch_defaults_m3.g.dart:19-24, 53-58,
// 87-92), without an opacity of its own (switch.dart:901, 1060-1061).
//
// The thumb can be dragged: it follows a finger from 18 pixels on and a mouse from one. At
// the release only its place counts: from the middle on the switch is on. A drag that
// changes the value ends as a tap does, with toggled(), released() and clicked(); one that
// does not ends with canceled(). An app that does not take the new value sees the thumb go
// back. A press that goes more than 18 pixels up or down is no tap any more and changes
// nothing, as in the source; pressed stays true until the release all the same, which is Qt's
// way and not the source's. See switchinput.h. The template's position is that of its own
// drag and not where the thumb is drawn.
//
// A switch that is made shows its value at once. So does a SwitchListTile that a ListView
// uses again for another row (reuseItems); a Switch inside a delegate is told by the app:
//
//     delegate: Item {
//         ListView.onReused: mySwitch.settle()
//         ...
//     }
//
// Open:
// - icons and images in the thumb, and the source's color arguments;
// - the source shows the hover and the focus on ios and android only after a key was pressed
//   (see CheckBox.qml);
// - images of the original for everything but off and on, enabled, in the light theme (the
//   scene list_tile/switch): the rest is checked against the source's numbers until they are
//   made (the scenes switch/).
//
// The control is the source's box: 60 wide, and 48 high where Theme.tapTargetSize is
// Theme.Padded (ios, android), 40 where it is Theme.ShrinkWrap (the desktop)
// (switch.dart:564-593). The source's Switch has no label; text is not drawn and names
// the control for assistive technology. Toggling by a tap and the Space key, the role and
// the checked state come from QtQuick.Templates.Switch. Return and Enter toggle it as
// well: the source's ActivateIntent (flutter 3.47.9: widgets/toggleable.dart:117,
// widgets/app.dart:1265-1267, 1346-1348).
T.Switch {
    id: control

    // Shows the state of the moment without a way to it: for a switch in a delegate that a
    // list gives to another row (see above)
    function settle() {
        (control.indicator as SwitchIndicator)?.settle();
    }

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset, implicitIndicatorWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset, implicitIndicatorHeight + topPadding + bottomPadding)

    // The template says this itself only while an assistive technology is listening
    Accessible.name: control.text
    Accessible.checkable: true
    Accessible.checked: control.checked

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
    // ActivateIntent (flutter 3.47.9: widgets/app.dart:1265-1267, 1346-1348, chosen at
    // 1392-1403)
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    // the hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    indicator: SwitchIndicator {
        x: control.leftPadding + (control.availableWidth - width) / 2
        y: control.topPadding + (control.availableHeight - height) / 2
        button: control
        checked: control.checked
        pressed: control.pressed
        hovered: sensor.hovered
        focused: control.visualFocus
        mirrored: control.mirrored
        // switch.dart:579-580
        padded: control.Theme.tapTargetSize === Theme.Padded
    }
}
