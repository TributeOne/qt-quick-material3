// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the delete button its RawChip builds around the
// delete icon (chip.dart:1247-1305) and where the chip's render object hands a tap to it
// (chip.dart:1886-1909, 2377-2414), and from the Flutter framework 3.47.9
// (https://github.com/flutter/flutter): the deadline of its tap recognizer (gestures/tap.dart,
// gestures/constants.dart).
// Copyright 2013 The Flutter Authors. Copyright 2014 The Flutter Authors. Used under the
// BSD 3-Clause License, see THIRD_PARTY_NOTICES.md. The Qt integration and all changes are
// part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The delete button of a chip: a button of its own inside the chip, over the end of it. Not
// for apps: a helper of RawChip, which makes it while the chip can be deleted, lays it over
// the strip of the chip where a tap is the delete icon's (ChipLayout::deleteButtonFor()) and
// tells of its clicked() as deleted(). The reference C below is chip.dart.
//
// It draws nothing. The icon is the content's (ChipContent.qml), and what shows that it is
// hovered, focused or pressed is in the chip's container, below the content, where the
// source's ink is (ChipDeleteInk.qml).
//
// It lies over the chip, so a press in it is its own and never the chip's: the chip is not
// pressed, shows no press and does not toggle, as in the source, where the chip's InkWell
// starts no splash while a child of it is pressed (ink_well.dart:1205-1210) and the tap goes
// to the inner of the two (flutter: gestures/arena.dart:157-177). The chip stays hovered
// while a mouse is over the button, which is inside it.
//
// The press as the ink shows it, inkDown, is the source's tap down. It is late for every
// pointer: the tap of the delete button competes with the tap of the chip around it, so
// nobody has won at the press, and the recognizer tells of the tap down at its deadline
// (flutter: gestures/tap.dart:212, 343-345, 370-376), kPressTimeout, 100 ms (flutter:
// gestures/constants.dart:14). A pointer that is lifted before the deadline has the tap down
// and the tap together, with the lift (flutter: gestures/tap.dart:348-354). Space presses it
// at once. In a chip that takes no tap itself (alone) nothing competes, and the press is a tap
// down at once (flutter: gestures/arena.dart:254-276, gestures/tap.dart:348-355), but for a
// finger on a button with a tooltip, whose long press competes then (flutter:
// widgets/raw_tooltip.dart:632-650).
//
// The keyboard: a focus stop of its own after the chip (its InkWell is one, C:1291-1297),
// for the keyboard and not for a click, as the chip; Space, Return and Enter click it, the
// source's ActivateIntent (flutter: widgets/app.dart:1265-1267, 1346-1348).
//
// tooltip is the source's deleteButtonTooltipMessage: a Tooltip with that message around the
// button, only while the chip is enabled (C:1286-1290). name is the button's name for
// assistive technology, for which it is a button of its own inside the chip (C:2449-2453):
// the chip gives it the tooltip's message, as an IconButton without a text is named by its
// tooltip (buttons/IconButton.qml), and a name also where there is no message, since an
// element without a name, a value and a description is none on iOS. The name does not go
// with the tooltip of a disabled chip.
//
// Known deviations from the source: the focused state is the control's visualFocus, and
// Return and Enter click without a press image, as with the chip (RawChip.qml). For
// assistive technology the button is as large as the strip it takes taps in, where the
// source gives it a square of 48, 40 where the theme shrinks tap targets, changed by the
// visual density, around the icon's middle (C:1276-1285, 2455-2462). The tooltip is around
// that strip, where the source's is around the icon's 18.
T.AbstractButton {
    id: control

    // The message of the button's tooltip; empty: none
    property string tooltip
    // The button's name for assistive technology
    property string name

    // Whether the chip takes no tap itself (see above)
    property bool alone: false

    // Whether a mouse is over the button
    readonly property bool mouseOver: sensor.hovered
    // The press as the ink shows it (see above), and whether it is the keyboard's
    readonly property bool inkDown: inkPress.down
    readonly property bool inkByKey: inkPress.key

    // The press the ink shows ended as a tap, or it was given up: told after inkDown turned
    // false (StateLayer.confirm(), StateLayer.cancel())
    signal inkConfirmed
    signal inkCanceled

    // A button of its own inside the chip (C:2449-2453)
    Accessible.role: Accessible.Button
    Accessible.name: control.name

    // The keyboard gives the focus, a tap or a click does not (see RawChip.qml)
    focusPolicy: Qt.TabFocus

    onDownChanged: {
        if (control.down) {
            if (inkPress.key || (control.alone && !(PointerWatch.finger && control.tooltip !== "")))
                inkPress.down = true;
            else
                pressTimeout.restart();
            return;
        }
        inkPress.pending = pressTimeout.running;
        pressTimeout.stop();
        inkPress.key = false;
        inkPress.down = false;
        control.inkCanceled();
    }
    onReleased: {
        // A word still being composed is in a text field's text before clicked()
        // (textfield/composedtext.h)
        ComposedText.commit();
        if (inkPress.pending) {
            inkPress.pending = false;
            inkPress.down = true;
            inkPress.down = false;
        }
        // only a release is a tap (StateLayer.confirm)
        control.inkConfirmed();
    }
    onCanceled: inkPress.pending = false

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat)
            inkPress.key = true;
        event.accepted = false;
    }
    Keys.onReturnPressed: control.click()
    Keys.onEnterPressed: control.click()

    QtObject {
        id: inkPress

        // Whether the ink shows the press
        property bool down: false
        // The pointer was lifted before the deadline: the tap down comes with the release
        property bool pending: false
        // Space pressed the control, not a pointer
        property bool key: false
    }

    SequentialAnimation {
        id: pressTimeout

        PauseAnimation {
            duration: 100 // kPressTimeout (flutter: gestures/constants.dart:14)
        }

        ScriptAction {
            script: inkPress.down = true
        }
    }

    // The hover of a mouse, never that of a finger
    HoverSensor {
        id: sensor
    }

    // Only while the chip is enabled (C:1286-1290); the button has a name, and the message
    // is not also its description
    AttachedTooltip {
        target: control
        message: control.enabled ? control.tooltip : ""
        excludeFromSemantics: true
    }
}
