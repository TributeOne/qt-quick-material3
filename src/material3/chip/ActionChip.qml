// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ActionChip (action_chip.dart:97) with the
// Material 3 defaults (generated/action_chip_defaults_m3.g.dart) on its RawChip (chip.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that does something when it is tapped: the source's ActionChip, and with elevated its
// ActionChip.elevated. With an icon as avatar it is Material 3's assist chip, without one its
// suggestion chip (action_chip.dart:63-82). What it shares with the other chips is said in
// RawChip.qml.
//
// clicked() is the source's onPressed, and enabled false its chip without one
// (action_chip.dart:225). avatar and tooltip are the source's. It is never selected, so it is a
// plain button for assistive technology and has no check mark, and it cannot be deleted:
// checkable, checked, showCheckmark and deletable are not for it. Its label is onSurface, also
// while it is disabled.
RawChip {
    id: control

    // The source's ActionChip.elevated (action_chip.dart:142)
    property bool elevated: false

    defaults: ChipDefaults {
        id: values

        control: control
        selectable: false
        tellsSelection: false
        elevated: control.elevated
        // labelStyle (generated/action_chip_defaults_m3.g.dart:34-35)
        labelColor: values.colors.onSurface
    }
}
