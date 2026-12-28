// SPDX-License-Identifier: BSD-3-Clause
// Derived from Flutter's Material library (the package material_ui 1.14.0,
// https://github.com/flutter/packages): its FilterChip (filter_chip.dart:73) with the
// Material 3 defaults (generated/filter_chip_defaults_m3.g.dart) on its RawChip (chip.dart).
// Copyright 2013 The Flutter Authors. Used under the BSD 3-Clause License, see
// THIRD_PARTY_NOTICES.md. The Qt integration and all changes are part of this project
// (BSD-3-Clause, see LICENSE).

import QtQuick
import Material3

// A chip that is selected or not, to filter what is shown: the source's FilterChip, and with
// elevated its FilterChip.elevated. What it shares with the other chips, its sizes, parts,
// delete button and deviations from the source, is said in RawChip.qml.
//
// It is checkable from the start, so a tap toggles checked, the source's selected, and
// toggled() tells of it, where the source calls onSelected with the other value
// (chip.dart:1100-1111) and leaves the change to the app; an app that decides itself sets
// checkable to false and checked in clicked(). enabled false is the source's chip without
// onSelected (filter_chip.dart:250). avatar, showCheckmark, tooltip, deletable with deleted(),
// deleteIcon and deleteButtonTooltipMessage are the source's.
//
// Material 3 has this chip in an elevated form too, a named constructor of the source and a
// property here (docs/decisions/0015): a fill close to the surface's, no side, and a shadow of
// the elevation 1 while it is enabled (ChipDefaults.qml). The flat one has the elevation 1 while
// a pointer taps it only, and a shadow then while it is selected.
RawChip {
    id: control

    // The source's FilterChip.elevated (filter_chip.dart:134)
    property bool elevated: false

    // onSelected with the other value (chip.dart:1109)
    checkable: true

    defaults: ChipDefaults {
        control: control
        elevated: control.elevated
    }
}
