// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the choice of AM and PM of its
// time picker (time_picker.dart, _DayPeriodControl).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// AM and PM of a TimePicker, one above the other or side by side. Not for apps. Short reference: T
// time_picker.dart.
//
// Side by side the corners of AM are the left ones and those of PM the right ones, whatever the
// writing direction is: the source cuts them that way (T:704-722) while the row they stand in is
// mirrored (T:749-757), so in a language from right to left the round corners of both are in the
// middle. That is what the source draws and is kept.
Item {
    id: root

    required property TimePickerModel model
    // Side by side
    property bool landscape: false
    property bool mirrored: false

    readonly property TimePickerPeriodButton amButton: am
    readonly property TimePickerPeriodButton pmButton: pm

    // The box and what a finger needs, 48 for each (T:670-673, 721-724;
    // generated/time_picker_defaults_m3.g.dart:59-66)
    readonly property size boxSize: root.landscape ? Qt.size(216, 38) : Qt.size(52, 80)
    readonly property real space: root.landscape ? (48 - root.boxSize.height) / 2 : (96 - root.boxSize.height) / 2

    implicitWidth: root.boxSize.width
    implicitHeight: root.landscape ? 48 : 96

    TimePickerPeriodButton {
        id: am

        model: root.model
        later: false
        x: root.landscape && root.mirrored ? root.width / 2 : 0
        width: root.landscape ? root.width / 2 : root.width
        height: root.landscape ? root.height : root.height / 2
        topInset: root.space
        bottomInset: root.landscape ? root.space : 0
        topLeftRadius: 8
        topRightRadius: root.landscape ? 0 : 8
        bottomLeftRadius: root.landscape ? 8 : 0
    }

    TimePickerPeriodButton {
        id: pm

        model: root.model
        later: true
        x: root.landscape && !root.mirrored ? root.width / 2 : 0
        y: root.landscape ? 0 : root.height / 2
        width: root.landscape ? root.width / 2 : root.width
        height: root.landscape ? root.height : root.height / 2
        topInset: root.landscape ? root.space : 0
        bottomInset: root.space
        topRightRadius: root.landscape ? 8 : 0
        bottomLeftRadius: root.landscape ? 0 : 8
        bottomRightRadius: 8
    }
}
