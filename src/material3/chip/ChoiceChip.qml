// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its ChoiceChip (choice_chip.dart:65) with the
// Material 3 defaults in the same file on its RawChip (chip.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that is one choice of a set: the source's ChoiceChip, and with elevated its
// ChoiceChip.elevated. It looks and moves as a FilterChip does, value for value
// (ChipDefaults.qml); what it shares with the other chips is said in RawChip.qml.
//
// It is checkable from the start, so a tap toggles checked, the source's selected, where the
// source calls onSelected with the other value (chip.dart:1100-1111). That only one of a set is
// selected is the app's in the source; here a ButtonGroup of Qt Quick Controls does it, or
// autoExclusive, and a tap on the chip that is selected then leaves it selected. Without them a
// second tap takes the selection away, as the source's example does. enabled false is the
// source's chip without onSelected (choice_chip.dart:221). avatar, showCheckmark and tooltip are
// the source's. It has no delete button: deletable is not for it.
RawChip {
    id: control

    // The source's ChoiceChip.elevated (choice_chip.dart:120)
    property bool elevated: false

    // onSelected with the other value (chip.dart:1109)
    checkable: true

    defaults: ChipDefaults {
        control: control
        elevated: control.elevated
    }
}
