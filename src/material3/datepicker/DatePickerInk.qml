// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the ink of a day and of a year of its date
// pickers (calendar_date_picker.dart, ink_well.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import QtQuick.Templates as T
import Material3

// The ink of a DatePickerCell, made with the first hover, focus or press. Not for apps. That of a
// day ends with the circle in the middle of its cell, the customBorder of its InkResponse
// (calendar_date_picker.dart:1465-1466), and its ripple grows as in the whole cell
// (ink_ripple.dart:43-53); that of a year fills its cell (calendar_date_picker.dart:1727-1733).
//
// That of a finger begins 100 ms after it went down, where something around may want it to scroll,
// and with the release of a shorter tap; else, and that of a mouse or a key, at once. ink/TapDown.qml has the source
// of it, and is not used: a cell would need one before its first press.
Item {
    id: root

    required property InkOnNeed ink
    readonly property T.AbstractButton control: root.ink.control as T.AbstractButton
    // not by the parent, which it gets after it is made
    readonly property DatePickerCell cell: root.control.background as DatePickerCell
    readonly property real diameter: Math.min(root.cell.width, root.cell.height)

    // The parts, for tests
    readonly property alias stateLayer: stateLayer
    readonly property alias pressLayer: pressLayer

    x: root.cell.round ? (root.cell.width - root.width) / 2 : 0
    y: root.cell.round ? (root.cell.height - root.height) / 2 : 0
    width: root.cell.round ? root.diameter : root.cell.width
    height: root.cell.round ? root.diameter : root.cell.height

    StateLayer {
        id: stateLayer

        anchors.fill: parent
        radius: root.cell.round ? Shapes.full : 0
        color: root.ink.overlayColor
        // generated/date_picker_defaults_m3.g.dart:93-117, 160-184
        hoverOpacity: 0.08
        focusOpacity: 0.1
        hovered: root.ink.begun && root.ink.hovered
        focused: root.ink.begun && root.control.visualFocus
    }

    StateLayer {
        id: pressLayer

        anchors.fill: parent
        radius: root.cell.round ? Shapes.full : 0
        color: root.ink.pressedColor
        pressedOpacity: 0.1
        rippleRect: Qt.rect(-root.x, -root.y, root.cell.width, root.cell.height)
        pressed: tapDown.down
        pressX: root.control.pressX - root.x
        pressY: root.control.pressY - root.y
    }

    QtObject {
        id: tapDown

        // Whether the ink shows the press
        property bool down: false
        // The finger was lifted before the deadline: the tap down comes with the release
        property bool pending: false
    }

    SequentialAnimation {
        id: deadline

        PauseAnimation {
            duration: 100 // kPressTimeout (flutter 3.47.9: gestures/constants.dart:14)
        }

        ScriptAction {
            script: tapDown.down = true
        }
    }

    function begin(): void {
        if (PointerWatch.finger && !root.byKey() && root.mayBeScrolled())
            deadline.restart();
        else
            tapDown.down = true;
    }

    // Whether a Flickable around it has more than it shows. Without that a scroller takes no part in
    // the source's gesture arena, and the tap has it alone: the one month of a short range (flutter:
    // widgets/scroll_physics.dart:218-227, widgets/scroll_position_with_single_context.dart:110,
    // widgets/scrollable.dart:776-787).
    function mayBeScrolled(): bool {
        for (let item = root.control.parent; item; item = item.parent) {
            const scroller = item as Flickable;
            if (scroller !== null && scroller.interactive && (scroller.contentWidth > scroller.width || scroller.contentHeight > scroller.height))
                return true;
        }
        return false;
    }

    function byKey(): bool {
        return (root.control as DatePickerDay)?.pressedByKey ?? (root.control as DatePickerYear)?.pressedByKey ?? false;
    }

    Connections {
        // The press that the ink was made for
        function onBegunChanged() {
            if (root.control.down)
                root.begin();
        }

        target: root.ink
    }

    Connections {
        function onDownChanged() {
            if (root.control.down) {
                if (root.ink.begun)
                    root.begin();
                return;
            }
            tapDown.pending = deadline.running;
            deadline.stop();
            tapDown.down = false;
            pressLayer.cancel();
        }

        function onReleased() {
            if (tapDown.pending) {
                tapDown.pending = false;
                tapDown.down = true;
                tapDown.down = false;
            }
            // only a release is a tap (StateLayer.confirm)
            pressLayer.confirm();
        }

        function onCanceled() {
            tapDown.pending = false;
        }

        target: root.control
    }
}
