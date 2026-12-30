// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): the choice of AM and PM of its
// time picker (time_picker.dart, _DayPeriodControl).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The look of Material 3 Expressive is derived from Material's library for
// Jetpack Compose, Compose Material 3 1.5.0
// (https://developer.android.com/jetpack/androidx/releases/compose-material3): the vibrant form of
// its time picker (commonMain/androidx/compose/material3/TimePicker.kt). Copyright 2023 The Android
// Open Source Project. Used under the Apache License, Version 2.0, see THIRD_PARTY_NOTICES.md. The
// Qt integration and all changes are part of this project (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// AM and PM of a TimePicker, one above the other or side by side. Not for apps. Short reference: T
// time_picker.dart.
//
// Side by side the corners of AM are the left ones and those of PM the right ones, whatever the
// writing direction is: the source cuts them that way (T:704-722) while the row they stand in is
// mirrored (T:749-757), so in a language from right to left the round corners of both are in the
// middle. That is what the source draws and is kept.
//
// With Material 3 Expressive they are two buttons with a gap, whose corners are their own
// (TimePickerPeriodButton.qml): 56 x 56 with 8 between them, or half of 216 x 40 less a gap of 16
// (TimePicker.kt:1462-1472, 2563-2582, 2634-2654). The sides are as above; Compose leaves AM left also
// from right to left.
Item {
    id: root

    required property TimePickerModel model
    // Side by side
    property bool landscape: false
    property bool mirrored: false

    readonly property TimePickerPeriodButton amButton: am
    readonly property TimePickerPeriodButton pmButton: pm

    readonly property bool expressive: root.Theme.styleVariant === Theme.Material3Expressive
    readonly property real gap: root.expressive ? (root.landscape ? 16 : 8) : 0
    readonly property real buttonWidth: root.landscape ? (root.width - root.gap) / 2 : root.width
    readonly property real buttonHeight: root.landscape ? root.height : (root.height - root.gap) / 2

    // The box and what a finger needs, 48 for each (T:670-673, 721-724;
    // generated/time_picker_defaults_m3.g.dart:59-66)
    readonly property size boxSize: root.landscape ? Qt.size(216, root.expressive ? 40 : 38) : root.expressive ? Qt.size(56, 120) : Qt.size(52, 80)
    readonly property real space: root.landscape ? (48 - root.boxSize.height) / 2 : root.expressive ? 0 : (96 - root.boxSize.height) / 2

    implicitWidth: root.boxSize.width
    implicitHeight: root.landscape ? 48 : root.expressive ? 120 : 96

    TimePickerPeriodButton {
        id: am

        model: root.model
        later: false
        x: root.landscape && root.mirrored ? root.buttonWidth + root.gap : 0
        width: root.buttonWidth
        height: root.buttonHeight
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
        x: root.landscape && !root.mirrored ? root.buttonWidth + root.gap : 0
        y: root.landscape ? 0 : root.buttonHeight + root.gap
        width: root.buttonWidth
        height: root.buttonHeight
        topInset: root.landscape ? root.space : 0
        bottomInset: root.space
        topRightRadius: root.landscape ? 8 : 0
        bottomLeftRadius: root.landscape ? 0 : 8
        bottomRightRadius: 8
    }
}
